let plus: int -> int -> int = func x y { x + y };
let times: int -> int -> int = func x y { x * y };

// Higher order function.
let do_twice: (int -> int) -> (int -> int) = func f {
  func x { f (f x) }
};

// If then else.
// Block or expr inside then / else.
let fact: int -> int = func n {
  if n <= 1 then 1 else n * (fact (n-1))
};

// Closures and captures.
let foo: () -> (int -> int) = func _ {
  let x : int = 5;
  let f: int -> int = func y {
    plus x y
  };
  f
};

let compose: (int -> int) -> (int -> int) -> int -> int = func f g x {
  f (g x)
};

let main: () -> int = func _ {
  // Partial application.
  let plus5: int -> int = plus 5;
  print_int (plus5 10);

  // Lambda assigned to a binding.
  let plus6: int -> int = func y { plus 6 y };
  print_int (plus6 10);

  print_int (do_twice (plus 5) 10);
  print_int (collatz 10);
  print_int (foo () 1);
  print_int (compose (plus 1) (times 2) 1);

  0
};
