;"ferry.moo -- a rowing ferry that carries passengers between two landings."
;"Paste into a MOO session as a programmer.  Comment lines start with ';'."

@create $thing called "Ferry", "ferry", "rowing boat"
@describe "Ferry" as "A broad, flat rowing boat tied up with a length of tarred rope."
@set "Ferry".aliases to {"ferry", "boat", "rowing boat"}

@property Ferry.near_bank #120 rc
@property Ferry.far_bank #121 rc
@property Ferry.side 1 rc
@property Ferry.capacity 4 rc
@property Ferry.passengers {} r
@property Ferry.crossing 0 r
@property Ferry.fare 2 rc
@property Ferry.takings 0 r
@property Ferry.ledger {} r
@property Ferry.messages {"The oars creak.", "Water slaps the hull.", "A heron watches you pass.", "Spray comes over the bow."} rc

@verb Ferry:here tnt rxd
@program Ferry:here
if (this.side == 1)
  return this.near_bank;
else
  return this.far_bank;
endif
.

@verb Ferry:there tnt rxd
@program Ferry:there
return this.side == 1 ? this.far_bank | this.near_bank;
.

@verb Ferry:announce tnt rxd
@program Ferry:announce
text = tostr(args[1]);
for who in (this.passengers)
  who:tell(text);
endfor
shore = this:here();
if (valid(shore))
  shore:announce_all_but(this.passengers, "From the ferry: " + text);
endif
.

@verb Ferry:board this none none
@program Ferry:board
if (this.crossing)
  player:tell("The ferry is already out on the water.");
  return;
elseif (player in this.passengers)
  player:tell("You are already aboard.");
  return;
elseif (length(this.passengers) >= this.capacity)
  player:tell("There is no room; the boat sits low enough as it is.");
  return;
endif
this.passengers = listappend(this.passengers, player);
player:tell("You step carefully into the boat.");
this:announce(player.name + " climbs aboard.");
.

@verb Ferry:leave this none none
@program Ferry:leave
index = player in this.passengers;
if (!index)
  player:tell("You are not aboard.");
  return;
endif
if (this.crossing)
  player:tell("You would have to swim.");
  return;
endif
this.passengers = listdelete(this.passengers, index);
player:tell("You clamber back on to the landing.");
this:announce(player.name + " leaves the boat.");
.

@verb Ferry:row this none none
@program Ferry:row
if (!(player in this.passengers))
  player:tell("You need to be aboard to take the oars.");
  return;
endif
if (this.crossing)
  player:tell("Someone is already rowing.");
  return;
endif
this.crossing = 1;
this:announce(player.name + " takes up the oars and pushes off.");
strokes = 4 + random(3);
rower = player;
fork trip (2)
  for stroke in [1..strokes]
    suspend(2);
    if (!valid(rower) || !(rower in this.passengers))
      this:announce("The boat drifts with nobody at the oars.");
      break;
    endif
    message = this.messages[random($)];
    this:announce(message);
    if (stroke % 3 == 0 && stroke < strokes)
      this:announce(tostr("About ", strokes - stroke, " strokes to go."));
    endif
  endfor
  this:arrive(rower);
endfork
.

@verb Ferry:arrive tnt rxd
@program Ferry:arrive
rower = args[1];
this.side = 3 - this.side;
this.crossing = 0;
destination = this:here();
this:announce("The keel grates on shingle at " + destination.name + ".");
count = 0;
for who in (this.passengers)
  if (who != rower)
    count = count + this:collect(who);
  endif
  who:moveto(destination);
endfor
this:record(rower, length(this.passengers), count);
this.passengers = {};
this:moveto(destination);
.

@verb Ferry:collect tnt rxd
@program Ferry:collect
passenger = args[1];
try
  purse = passenger.pennies;
except err (E_PROPNF, E_PERM)
  return 0;
endtry
if (purse < this.fare)
  passenger:tell("The rower waves your coins away. Pay another day.");
  return 0;
endif
passenger.pennies = purse - this.fare;
this.takings = this.takings + this.fare;
passenger:tell("You hand over ", this.fare, " pennies for the crossing.");
return this.fare;
.

@verb Ferry:record tnt rxd
@program Ferry:record
entry = {time(), args[1], args[2], args[3]};
this.ledger = listappend(this.ledger, entry);
while (length(this.ledger) > 20)
  this.ledger = listdelete(this.ledger, 1);
endwhile
.

@verb Ferry:ledger this none none rd
@program Ferry:ledger
if (player != this.owner && !player.wizard)
  player:tell("The ledger is the owner's business.");
  return E_PERM;
endif
if (!this.ledger)
  player:tell("No crossings yet.");
  return;
endif
total = 0;
n = 0;
for entry in (this.ledger)
  n = n + 1;
  total = total + entry[4];
  who = valid(entry[2]) ? entry[2].name | "someone long gone";
  player:tell(tostr(n, ". ", ctime(entry[1]), "  ", who, "  aboard: ", entry[3], "  paid: ", entry[4]));
endfor
average = total / n;
player:tell(tostr("Total ", total, " pennies, ", average, " per crossing."));
.

@verb Ferry:fare any at this
@program Ferry:fare
if (player != this.owner)
  player:tell("Only the owner sets the fare.");
  return;
endif
amount = tonum(dobjstr);
if (amount < 0 || amount > 10 ^ 2)
  player:tell("Pick something between 0 and 100.");
else
  this.fare = amount;
  player:tell("The fare is now ", amount, ".");
endif
.

@verb Ferry:look_self tnt rxd
@program Ferry:look_self
player:tell(this.description);
if (this.crossing)
  player:tell("It is out on the river.");
else
  here = this:here();
  there = this:there();
  player:tell("It is moored at " + here.name + ", ready for " + there.name + ".");
endif
names = {};
for who in (this.passengers)
  names = listappend(names, who.name);
endfor
if (names)
  player:tell("Aboard: " + $string_utils:english_list(names) + ".");
endif
.
