let (let*) = Result.bind
module StringMap = Map.Make(String)
module IntMap = Map.Make(Int)
module IntSet = Set.Make(Int)


type ttype =
  | TBool
  | TInt
  | TVar of int
  | TFunc of ttype * ttype
let rec type_to_str (t : ttype) : string = match t with
  | TBool -> "TBool"
  | TInt -> "TInt"
  | TVar v -> "TVar(" ^ string_of_int v ^ ")"
  | TFunc (t1, t2) -> "(" ^ type_to_str t1 ^ " -> " ^ type_to_str t2 ^ ")"


type substit = ttype IntMap.t
let rec apply (s : substit) (t : ttype) : ttype = match t with
  | TVar x -> (
    match IntMap.find_opt x s with
      | Some t1 -> t1
      | None -> t
  )
  | TFunc (a, b) -> TFunc (apply s a, apply s b)
  | _ -> t
let compose (s2 : substit) (s1 : substit) : substit =
  let s1 = IntMap.map (apply s2) s1 in
  IntMap.union (fun _ t1 _ -> Some t1) s1 s2


let rec occurs (t : ttype) (x : int) : bool = match t with
  | TVar v -> x = v
  | TFunc (a, b) -> occurs a x || occurs b x
  | _ -> false
let rec unify (t1 : ttype) (t2 : ttype) : (substit, string) result = match (t1, t2) with
  | TBool, TBool -> Ok (IntMap.empty)
  | TInt, TInt -> Ok (IntMap.empty)
  | TVar v, t -> (
    match t with
      | TVar x when x = v -> Ok (IntMap.empty)
      | _ -> if occurs t v
        then Error (type_to_str (TVar v) ^ " occurs in " ^ type_to_str t)
        else Ok (IntMap.singleton v t)
    )
  | t, TVar v -> unify (TVar v) t
  | TFunc (a1, a2), TFunc (b1, b2) -> (
    let* s1 = unify a1 b1 in
    let* s2 = unify (apply s1 a2) (apply s1 b2) in
    Ok (compose s2 s1)
  )
  | _ -> Error ("Cannot unify " ^ type_to_str t1 ^ " with " ^ type_to_str t2 ^ ".")


type expr =
  | Bool of bool
  | Int of int
  | Var of string
  | Func of string * expr
  | Apply of expr * expr
  | Let of string * expr * expr
  | LetRec of string * expr * expr
let rec expr_to_str (e : expr) : string = match e with
  | Bool x -> string_of_bool x
  | Int x -> string_of_int x
  | Var x -> x
  | Func (p, e) -> "Func(" ^ p ^ ", " ^ expr_to_str e ^ ")"
  | Apply (e1, e2) -> "Apply(" ^ expr_to_str e1 ^ ", " ^ expr_to_str e2 ^ ")"
  | Let (name, expr, body) -> "Let(" ^ name ^ " = " ^ expr_to_str expr ^
                                 " in " ^ expr_to_str body ^ ")"
  | LetRec (name, expr, body) -> "LetRec(" ^ name ^ " = " ^ expr_to_str expr ^
                                 " in " ^ expr_to_str body ^ ")"

type scheme = IntSet.t * ttype
let apply_scheme (s : substit) ((bound, t): scheme) : scheme =
  let s = IntMap.filter (fun x _ -> not (IntSet.mem x bound)) s in
  (bound, apply s t)

type env = scheme StringMap.t
let apply_env (s : substit) (env : env) : env = StringMap.map (apply_scheme s) env
let new_type_var : unit -> ttype =
  let count = ref 0 in
  fun () -> (incr count; TVar (!count))

let rec free_type_vars (t : ttype) : IntSet.t = match t with
  | TVar x -> IntSet.singleton x
  | TFunc (a, b) -> IntSet.union (free_type_vars a) (free_type_vars b)
  | _ -> IntSet.empty
let free_scheme_vars ((bound, t) : scheme) : IntSet.t =
  IntSet.diff (free_type_vars t) bound
let free_env_vars (env : env) : IntSet.t =
  StringMap.fold (fun _ scheme acc -> IntSet.union acc (free_scheme_vars scheme)) env IntSet.empty
let generalize (t : ttype) (env : env) : scheme =
  let bound = IntSet.diff (free_type_vars t) (free_env_vars env) in
  (bound, t)
let instantiate ((bound, t) : scheme) : ttype =
  IntSet.fold (fun x acc -> apply (IntMap.singleton x (new_type_var ())) acc) bound t


let rec infer (expr : expr) (env : env) : ((ttype * substit), string) result = match expr with
  | Bool _ -> Ok (TBool, IntMap.empty)
  | Int _ -> Ok (TInt, IntMap.empty)
  | Var name -> (
    match StringMap.find_opt name env with
      | Some scheme -> Ok (instantiate scheme, IntMap.empty)
      | None -> Error ("Variable '" ^ name ^ "' is undefined.")
  )
  | Func (param, body) -> (
    let param_type = new_type_var () in
    let env = StringMap.add param (IntSet.empty, param_type) env in
    let* body_type, s = infer body env in
    let param_type = apply s param_type in
    Ok (TFunc (param_type, body_type), s)
  )
  | Apply (f, arg) -> (
    let* f_type, s1 = infer f env in
    let env = apply_env s1 env in
    let* arg_type, s2 = infer arg env in
    let return_type = new_type_var () in
    let* s3 = unify (apply s2 f_type) (TFunc (arg_type, return_type)) in
    Ok (apply s3 return_type, compose s3 (compose s2 s1))
  )
  | Let (name, expr, body) -> (
    let* expr_type, s1 = infer expr env in
    let env = apply_env s1 env in
    let scheme = generalize expr_type env in
    let* body_type, s2 = infer body (StringMap.add name scheme env) in
    Ok (body_type, compose s2 s1)
  )
  | LetRec (name, expr, body) -> (
    let t = new_type_var () in
    let env' = StringMap.add name (IntSet.empty, t) env in
    let* expr_type, s1 = infer expr env' in
    let* s2 = unify (apply s1 t) expr_type in
    let s = compose s2 s1 in
    let env = apply_env s env in
    let scheme = generalize (apply s2 expr_type) env in
    let* body_type, s3 = infer body (StringMap.add name scheme env) in
    Ok (body_type, compose s3 s)
  )


let () =
  (*
    let id = func x -> x in
    let a = id 3 in
    id true
  *)
  let expr = (
    Let ("id",
      Func ("x", Var "x"),
      Let ("a",
        Apply (Var "id", Int 3),
        Apply (Var "id", Bool true)))
  ) in (
    match infer expr StringMap.empty with
      | Ok (t, _) -> print_string (type_to_str t)
      | Error e -> print_string e
  );
  print_char '\n'
