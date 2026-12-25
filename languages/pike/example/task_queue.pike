// A persistent queue of small jobs, with priorities and retries.
// Usage: task_queue.pike [--verbose] <file>

import Stdio;

constant DEFAULT_RETRIES = 3;
constant STATES = ({ "waiting", "running", "done", "failed" });

enum Priority {
  LOW,
  NORMAL = 5,
  HIGH = 10
}

typedef mapping(string:mixed) Record;

/* One job: what to run, how urgent it is and how often it was tried. */
class Task
{
  int id;
  string name;
  int priority;
  string state = "waiting";
  int attempts;
  array(string) notes = ({});

  void create(int number, string title, int|void urgency)
  {
    id = number;
    name = title;
    priority = urgency || NORMAL;
  }

  void annotate(string note, mixed ... args)
  {
    notes += ({ sprintf(note, @args) });
  }

  int is_finished()
  {
    return state == "done" || state == "failed";
  }

  Record to_record()
  {
    return ([
      "id": id,
      "name": name,
      "priority": priority,
      "state": state,
      "attempts": attempts,
      "notes": copy_value(notes),
    ]);
  }

  string _sprintf(int how)
  {
    return how == 'O' && sprintf("Task(%d, %q, %s)", id, name, state);
  }
}

class Queue
{
  protected array(Task) tasks = ({});
  protected mapping(string:function) handlers = ([]);
  protected int next_id = 1;
  int verbose;

  void register(string name, function handler)
  {
    handlers[name] = handler;
  }

  Task push(string name, int|void urgency)
  {
    Task task = Task(next_id++, name, urgency);
    tasks += ({ task });
    return task;
  }

  int size()
  {
    return sizeof(tasks);
  }

  Task next_task()
  {
    Task best;
    foreach(tasks, Task task)
    {
      if (task->state != "waiting")
        continue;
      if (!best || task->priority > best->priority)
        best = task;
    }
    return best;
  }

  void run_one(Task task)
  {
    function handler = handlers[task->name];
    if (!handler) {
      task->state = "failed";
      task->annotate("no handler for %s", task->name);
      return;
    }

    task->state = "running";
    task->attempts++;

    mixed result;
    mixed error = catch {
      result = handler(task);
    };

    if (error) {
      task->annotate("attempt %d: %s", task->attempts, describe_error(error));
      task->state = task->attempts < DEFAULT_RETRIES ? "waiting" : "failed";
    } else {
      task->state = "done";
      task->annotate("result: %O", result);
    }

    if (verbose)
      werror("%-8s #%03d %s\n", task->state, task->id, task->name);
  }

  int run()
  {
    int rounds = 0;
    Task task;
    while (task = next_task())
    {
      run_one(task);
      if (++rounds > 1000)
        break;
    }
    return rounds;
  }

  mapping(string:int) summary()
  {
    mapping(string:int) counts = ([]);
    foreach(STATES, string state)
      counts[state] = 0;
    foreach(tasks, Task task)
      counts[task->state] += 1;
    return counts;
  }

  string report()
  {
    String.Buffer out = String.Buffer();
    array(Task) sorted = Array.sort_array(tasks, lambda(Task a, Task b) {
      return a->priority < b->priority;
    });
    foreach(sorted; int position; Task task)
    {
      out->add(sprintf("%2d. %-12s %-8s x%d\n", position + 1, task->name,
                       task->state, task->attempts));
      foreach(task->notes, string note)
        out->add("      ", note, "\n");
    }
    return out->get();
  }

  void save(string path)
  {
    array(Record) records = map(tasks, lambda(Task t) { return t->to_record(); });
    Stdio.write_file(path, Standards.JSON.encode(records) + "\n");
  }

  int load(string path)
  {
    if (!Stdio.exist(path))
      return 0;
    string text = Stdio.read_file(path);
    foreach(Standards.JSON.decode(text), Record record)
    {
      Task task = push(record->name, record["priority"]);
      task->state = record->state == "running" ? "waiting" : record->state;
      task->attempts = record->attempts;
      task->notes = record->notes || ({});
    }
    return sizeof(tasks);
  }
}

int word_count(string text)
{
  multiset(string) separators = (< " ", "\t", "\n", ",", "." >);
  int words, inside;
  for (int i = 0; i < sizeof(text); i++)
  {
    if (separators[text[i..i]])
      inside = 0;
    else if (!inside) {
      inside = 1;
      words++;
    }
  }
  return words;
}

int fibonacci(int n)
{
  int a = 0, b = 1;
  while (n-- > 0)
  {
    int next = a + b;
    a = b;
    b = next;
  }
  return a;
}

int main(int argc, array(string) argv)
{
  Queue queue = Queue();
  string path = "queue.json";

  foreach(argv[1..], string arg)
  {
    switch (arg)
    {
      case "--verbose":
      case "-v":
        queue->verbose = 1;
        break;
      case "--help":
        write("usage: %s [--verbose] <file>\n", argv[0]);
        return 0;
      default:
        path = arg;
    }
  }

  queue->register("count", lambda(Task task) {
    return word_count("the quick brown fox, jumps over the lazy dog.");
  });
  queue->register("fibonacci", lambda(Task task) {
    return fibonacci(20 + task->priority);
  });
  queue->register("flaky", lambda(Task task) {
    if (task->attempts < 2)
      error("not ready yet (%d)\n", task->attempts);
    return "ok";
  });

  if (!queue->load(path))
  {
    queue->push("count", LOW);
    queue->push("fibonacci", HIGH);
    queue->push("flaky");
    queue->push("unknown", 0x2);
  }

  int rounds = queue->run();
  write(queue->report());

  mapping(string:int) counts = queue->summary();
  write("%d task(s) in %d round(s): %s\n", queue->size(), rounds,
        map(sort(indices(counts)), lambda(string key) {
          return key + "=" + counts[key];
        }) * ", ");

  float ratio = (float)counts->done / max(queue->size(), 1);
  write("success ratio: %.2f\n", ratio * 1.0e2);

  queue->save(path);
  return counts["failed"] ? 1 : 0;
}
