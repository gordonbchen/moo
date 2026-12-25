let fib = func n (
  if (n <= 1) then n else fib (n-1) + fib (n-2)
);
print_int (fib 10);
0
