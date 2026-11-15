let (let*) = Result.bind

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

(* TODO: use immutable map instead of hashtbl.*)
type substit = (int, ttype) Hashtbl.t
let empty_substit () = Hashtbl.create 0
let rec apply_substit (s : substit) (t : ttype) : ttype = match t with
  | TVar x -> (
    match Hashtbl.find_opt s x with
      | Some t1 -> t1
      | None -> t
  )
  | TFunc (a, b) -> TFunc (apply_substit s a, apply_substit s b)
  | _ -> t
let add_weak (h : ('a, 'b) Hashtbl.t) (k : 'a) (v : 'b) = match Hashtbl.find_opt h k with
  | Some x -> ()
  | None -> Hashtbl.add h k v
let compose_substit (s2 : substit) (s1 : substit) : substit =
  let s = Hashtbl.copy s2 in
  Hashtbl.filter_map_inplace (fun i t -> Some (apply_substit s1 t)) s;
  Hashtbl.iter (add_weak s) s1;
  s
(* BUG: compose is backwards. want S2 applied on S1. *)

let rec occurs (t : ttype) (x : int) : bool = match t with
  | TVar v -> x = v
  | TFunc (a, b) -> occurs a x || occurs b x
  | _ -> false
let rec unify (t1 : ttype) (t2 : ttype) : (substit, string) result = match (t1, t2) with
  | TBool, TBool -> Ok (empty_substit ())
  | TInt, TInt -> Ok (empty_substit ())
  | TVar v, t -> (
    match t with
      | TVar x when x = v -> Ok (empty_substit ())
      | _ -> if occurs t v
        then Error (type_to_str (TVar v) ^ " occurs in " ^ type_to_str t)
        else Ok (let s = Hashtbl.create 8 in Hashtbl.add s v t; s)
    )
  | t, TVar v -> unify (TVar v) t
  | TFunc (a1, a2), TFunc (b1, b2) -> (
    let* s1 = unify a1 b1 in
    let* s2 = unify (apply_substit s1 a2) (apply_substit s1 b2) in
    Ok (compose_substit s2 s1)
  )
  | _ -> Error ("Cannot unify " ^ type_to_str t1 ^ " with " ^ type_to_str t2 ^ ".")


type expr =
  | Bool of bool
  | Int of int
  | Var of string
  | Func of string * expr
  | Apply of expr * expr
let rec expr_to_str (e : expr) : string = match e with
  | Bool x -> string_of_bool x
  | Int x -> string_of_int x
  | Var x -> x
  | Func (p, e) -> "Func(" ^ p ^ ", " ^ expr_to_str e ^ ")"
  | Apply (e1, e2) -> "Apply(" ^ expr_to_str e1 ^ ", " ^ expr_to_str e2 ^ ")"

type env = (string, ttype) Hashtbl.t
let apply_substit_env (env : env) (s : substit) : unit =
  Hashtbl.filter_map_inplace (fun name t -> Some (apply_substit s t)) env
let get_new_type_var : unit -> ttype =
  let count = ref 0 in
  fun () -> (incr count; TVar (!count))

let rec infer (expr : expr) (env : env) : ((ttype * substit), string) result = match expr with
  | Bool _ -> Ok (TBool, empty_substit ())
  | Int _ -> Ok (TInt, empty_substit ())
  | Var name -> (
    match Hashtbl.find_opt env name with
      | Some t -> Ok (t, empty_substit ())
      | None -> Error ("Variable '" ^ name ^ "' is undefined.")
  )
  | Func (param, body) -> (
    let param_type = get_new_type_var () in
    let env' = Hashtbl.copy env in
    Hashtbl.replace env' param param_type;
    let* body_type, s = infer body env' in
    let param_type' = apply_substit s param_type in
    Ok (TFunc (param_type', body_type), s)
  )
  | Apply (f, arg) -> (
    let* f_type, s1 = infer f env in
    apply_substit_env env s1;
    let* arg_type, s2 = infer arg env in
    let return_type = get_new_type_var () in
    let* s3 = unify (apply_substit s2 f_type) (TFunc (arg_type, return_type)) in
    Ok (apply_substit s3 return_type, compose_substit s3 (compose_substit s2 s1))
  )

let () =
  print_string "Hello type inference world!\n"
