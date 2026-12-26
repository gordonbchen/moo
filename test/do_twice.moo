let do_twice = func f x (
  f (f x)
);

let add = func x y (
  x + y
);
let not = func x (
  !x
);

print_int (if (do_twice not true) then 1 else 0);
print_int (do_twice (add 5) 10);
0
