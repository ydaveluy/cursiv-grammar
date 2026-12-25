/*
 * calculator.b
 * A reverse polish calculator with a few library style routines,
 * written in the B of Ken Thompson.
 */

stacksize 100;
stack[100];
top 0;
memory[26];
primes[] 2, 3, 5, 7, 11, 13, 17, 19, 23, 29;
messages[] "stack empty*n", "stack full*n", "divide by zero*n";
line[80];
base 10;

push(v) {
  extrn stack, top, stacksize, error;
  if (top >= stacksize) {
    error(1);
    return;
  }
  stack[top++] = v;
}

pop() {
  extrn stack, top, error;
  if (top <= 0) {
    error(0);
    return(0);
  }
  return(stack[--top]);
}

error(n) {
  extrn messages;
  printf("error: %s", messages[n]);
}

/* print a number in the current base */
printn(n, b) {
  auto a;
  if (n < 0) {
    putchar('-');
    n = -n;
  }
  if (a = n / b)
    printn(a, b);
  putchar(n % b + '0');
}

getline(s, max) {
  auto c, i;
  i = 0;
  while ((c = getchar()) != '*e' & c != '*n') {
    if (i < max - 1)
      s[i++] = c;
  }
  s[i] = '*e';
  if (c == '*e' & i == 0)
    return(-1);
  return(i);
}

isdigit(c) {
  return('0' <= c & c <= '9');
}

isletter(c) {
  return('a' <= c & c <= 'z');
}

power(x, n) {
  auto r;
  r = 1;
  while (n > 0) {
    if (n & 1)
      r =* x;
    x =* x;
    n =>> 1;
  }
  return(r);
}

gcd(a, b) {
  auto t;
  while (b) {
    t = a % b;
    a = b;
    b = t;
  }
  return(a < 0 ? -a : a);
}

isprime(n) {
  extrn primes;
  auto i, d;
  if (n < 2) return(0);
  i = 0;
  while (i < 10) {
    d = primes[i++];
    if (n == d) return(1);
    if (n % d == 0) return(0);
  }
  d = 31;
  while (d * d <= n) {
    if (n % d == 0) return(0);
    d =+ 2;
  }
  return(1);
}

binary(op) {
  extrn error;
  auto a, b;
  b = pop();
  a = pop();
  switch (op) {
    case '+': push(a + b); goto done;
    case '-': push(a - b); goto done;
    case '**': push(a * b); goto done;
    case '/':
      if (b == 0) {
        error(2);
        goto done;
      }
      push(a / b);
      goto done;
    case '%': push(a % b); goto done;
    case '&': push(a & b); goto done;
    case '|': push(a | b); goto done;
    case '^': push(power(a, b)); goto done;
    case 'g': push(gcd(a, b)); goto done;
  }
done:
  ;
}

dump() {
  extrn stack, top, base;
  auto i;
  i = 0;
  while (i < top) {
    printn(stack[i], base);
    putchar(' ');
    i++;
  }
  putchar('*n');
}

command(c) {
  extrn memory, top, base;
  auto v, r;
  switch (c) {
    case 'p': {
      v = pop();
      printn(v, base);
      putchar('*n');
      push(v);
      return;
    }
    case 'd': v = pop(); push(v); push(v); return;
    case 'c': top = 0; return;
    case 'x': v = pop(); r = pop(); push(v); push(r); return;
    case 'h': base = 16; return;
    case 'o': base = 8; return;
    case 'n': base = 10; return;
    case 'i': push(isprime(pop())); return;
    case 'f': dump(); return;
    case 's': statistics(); return;
    case 'q': exit();
  }
  if (isletter(c)) {
    printf("unknown command %c*n", c);
    return;
  }
  binary(c);
}

eval(s) {
  extrn memory;
  auto i, c, n, reg;
  i = 0;
  while ((c = s[i++]) != '*e') {
    if (c == ' ' | c == '*t')
      ;
    else if (isdigit(c)) {
      n = c - '0';
      while (isdigit(s[i]))
        n = n * 10 + s[i++] - '0';
      push(n);
    } else if (c == '>') {
      reg = s[i++];
      if (isletter(reg))
        memory[reg - 'a'] = pop();
    } else if (c == '<') {
      reg = s[i++];
      if (isletter(reg))
        push(memory[reg - 'a']);
    } else
      command(c);
  }
}

/* sort the stack, smallest value at the bottom */
sort(v, n) {
  auto i, j, t, m;
  m = n / 2;
  while (m > 0) {
    i = m;
    while (i < n) {
      j = i - m;
      while (j >= 0 & v[j] > v[j + m]) {
        t = v[j];
        v[j] = v[j + m];
        v[j + m] = t;
        j =- m;
      }
      i++;
    }
    m =/ 2;
  }
}

search(v, n, x) {
  auto low, high, mid;
  low = 0;
  high = n - 1;
  while (low <= high) {
    mid = (low + high) >> 1;
    if (x < v[mid])
      high = mid - 1;
    else if (x > v[mid])
      low = mid + 1;
    else
      return(mid);
  }
  return(-1);
}

average() {
  extrn stack, top;
  auto i, sum, lo, hi;
  i = 0;
  if (top == 0)
    return(0);
  sum = 0;
  lo = hi = stack[0];
  for_:
  if (i < top) {
    sum =+ stack[i];
    lo = stack[i] < lo ? stack[i] : lo;
    hi = stack[i] > hi ? stack[i] : hi;
    i++;
    goto for_;
  }
  printf("low %d high %d sum %d*n", lo, hi, sum);
  return(sum / top);
}

statistics() {
  extrn stack, top;
  auto a, at;
  sort(stack, top);
  a = average();
  at = search(stack, top, a);
  if (at < 0)
    printf("average %d is not on the stack*n", a);
  else
    printf("average %d is at %d*n", a, at);
}

main() {
  extrn line, memory, top;
  auto i;

  i = 0;
  while (i < 26)
    memory[i++] = 0;
  printf("calculator, q to quit*n");
  while (getline(line, 80) >= 0) {
    eval(line);
    if (top > 0)
      dump();
  }
}
