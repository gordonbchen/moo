/**
 * @file ast.H
 * @brief Abstract Syntax Tree (AST) node definitions for compiler semantic
 * analysis and LLVM IR generation.
 *
 * Defines the AST hierarchy for language expressions, statements, declarations,
 * types, and top-level structures.
 */

#ifndef __AST_H
#define __AST_H

#include <iostream>
#include <list>
#include <string>

/**
 * @Brief All the classes in this namespace form a hierarchy of Abstract Syntax
 * Tree Node. You have the name of the classes and arguments for constructors.
 * It is your responsibility to implement all the print method, and the required
 * constructors to build the tree. Naturally, once constructors have been added
 * You can modify grammar.y to add the grammatical actions that build that part
 * of the AST.
 * I strongly suggest that you review all the classes below and come to terms
 * with where they will be useful in the grammar productions. Feel free to use
 * the generated documentation as well.
 */

namespace AST {
using namespace std;

/**
 * @class Node
 * @brief Abstract base class for all nodes in the Abstract Syntax Tree.
 */
class Node {
  public:
    /**
     * @brief Constructs a base AST Node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Node() {}

    /**
     * @brief Virtual destructor for AST Node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    virtual ~Node() {}

    /**
     * @brief Pretty-prints the AST node to an output stream.
     * @param os Target output stream.
     * @return ostream& Reference to the updated output stream.
     * @throws std::ios_base::failure If an error occurs during stream write
     * operations.
     * @note Thread Safety: Unsafe. Streams must not be accessed concurrently
     * without synchronization.
     */
    virtual ostream &print(ostream &os) const = 0;
};

/**
 * @class Expr
 * @brief Abstract base class for all expression AST nodes.
 */
class Expr : public Node {
  public:
    /**
     * @brief Constructs an expression node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Expr() : Node() {}
};

class Unary : public Expr {
  private:
    Expr *right;
    const char *op_str;

  public:
    Unary(Expr *right_, const char *op_str_) : right(right_), op_str(op_str_) {}

    ~Unary() override {
        delete right;
    }

    ostream &print(ostream &os) const override {
        os << "( " << op_str << ' ';
        return right->print(os) << ")";
    };
};

/**
 * @class Opposite
 * @brief AST node representing arithmetic negation (`-expr`).
 */
class Opposite : public Unary {
  public:
    /**
     * @brief Constructs an Opposite (unary minus) node.
     * @param op Pointer to target expression.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Opposite(Expr *expr_) : Unary(expr_, "-") {}
};

/**
 * @class Not
 * @brief AST node representing logical negation (`!expr`).
 */
class Not : public Unary {
  private:
    Expr *expr;

  public:
    /**
     * @brief Constructs a Not node.
     * @param op Pointer to target expression.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Not(Expr *expr_) : Unary(expr_, "NOT") {}
};

/**
 * @class Binary
 * @brief Abstract base class for binary operator expressions (`left op right`).
 */
class Binary : public Expr {
  private:
    Expr *left;
    Expr *right;
    const char *op_str;

  public:
    /**
     * @brief Constructs a Binary operation node.
     * @param l Left-hand operand node.
     * @param r Right-hand operand node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Binary(Expr *left_, Expr *right_, const char* op_str_)
        : left(left_), right(right_), op_str(op_str_) {}

    ~Binary() override {
        delete left;
        delete right;
    }

    /**
     * @brief Pretty-prints binary expression.
     * @param os Target output stream.
     * @return ostream& Reference to output stream.
     * @throws std::ios_base::failure On stream write failure.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        os << "(";
        left->print(os) << ' ' << op_str << ' ';
        return right->print(os) << ")";
    }
};

/**
 * @class Add
 * @brief AST node for addition expressions (`+`).
 */
class Add : public Binary {
  public:
    /**
     * @brief Constructs an Addition AST node.
     * @param l Left expression pointer.
     * @param r Right expression pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Add(Expr *l, Expr *r) : Binary(l, r, "ADD") {}
};

/**
 * @class Sub
 * @brief AST node for subtraction expressions (`-`).
 */
class Sub : public Binary {
  public:
    /**
     * @brief Constructs a Subtraction AST node.
     * @param l Left expression pointer.
     * @param r Right expression pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Sub(Expr *l, Expr *r) : Binary(l, r, "SUB") {}
};

/**
 * @class Mul
 * @brief AST node for multiplication expressions (`*`).
 */
class Mul : public Binary {
  public:
    /**
     * @brief Constructs a Multiplication AST node.
     * @param l Left expression pointer.
     * @param r Right expression pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Mul(Expr *l, Expr *r) : Binary(l, r, "MUL") {}
};

/**
 * @class Div
 * @brief AST node for division expressions (`/`).
 */
class Div : public Binary {
  public:
    /**
     * @brief Constructs a Division AST node.
     * @param l Left expression pointer.
     * @param r Right expression pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Div(Expr *l, Expr *r) : Binary(l, r, "DIV") {}
};

/**
 * @class Relational
 * @brief Base class for relational comparison operations (`<`, `<=`, `>`, `>=`,
 * `==`, `!=`).
 */
class Relational : public Binary {
  public:
    /**
     * @brief Constructs a Relational comparison node.
     * @param l Left operand.
     * @param r Right operand.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Relational(Expr *l, Expr *r, const char *op_str) : Binary(l, r, op_str) {}
};

/**
 * @class LThen
 * @brief AST node for less-than comparison (`<`).
 */
class LThen : public Relational {
  public:
    /**
     * @brief Constructs a Less-Than expression node.
     * @param l Left operand expression.
     * @param r Right operand expression.
     * @throws None
     * @note Thread Safety: Safe.
     */
    LThen(Expr *l, Expr *r) : Relational(l, r, "LT") {}
};

/**
 * @class LEThen
 * @brief AST node for less-than-or-equal comparison (`<=`).
 */
class LEThen : public Relational {
  public:
    /**
     * @brief Constructs a Less-Than-or-Equal expression node.
     * @param l Left operand expression.
     * @param r Right operand expression.
     * @throws None
     * @note Thread Safety: Safe.
     */
    LEThen(Expr *l, Expr *r) : Relational(l, r, "LEQ") {}
};

/**
 * @class GThen
 * @brief AST node for greater-than comparison (`>`).
 */
class GThen : public Relational {
  public:
    /**
     * @brief Constructs a Greater-Than expression node.
     * @param l Left operand expression.
     * @param r Right operand expression.
     * @throws None
     * @note Thread Safety: Safe.
     */
    GThen(Expr *l, Expr *r) : Relational(l, r, "GT") {}
};

/**
 * @class GEThen
 * @brief AST node for greater-than-or-equal comparison (`>=`).
 */
class GEThen : public Relational {
  public:
    /**
     * @brief Constructs a Greater-Than-or-Equal expression node.
     * @param l Left operand expression.
     * @param r Right operand expression.
     * @throws None
     * @note Thread Safety: Safe.
     */
    GEThen(Expr *l, Expr *r) : Relational(l, r, "GEQ") {}
};

/**
 * @class Equal
 * @brief AST node for equality comparison (`==`).
 */
class Equal : public Relational {
  public:
    /**
     * @brief Constructs an Equality expression node.
     * @param l Left operand expression.
     * @param r Right operand expression.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Equal(Expr *l, Expr *r) : Relational(l, r, "EQ") {}
};

/**
 * @class NEqual
 * @brief AST node for inequality comparison (`!=`).
 */
class NEqual : public Relational {
  public:
    /**
     * @brief Constructs an Inequality expression node.
     * @param l Left operand expression.
     * @param r Right operand expression.
     * @throws None
     * @note Thread Safety: Safe.
     */
    NEqual(Expr *l, Expr *r) : Relational(l, r, "NEQ") {}
};

/**
 * @class And
 * @brief AST node for logical AND operation (`&&`).
 */
class And : public Binary {
  public:
    /**
     * @brief Constructs a Logical AND expression node.
     * @param l Left expression pointer.
     * @param r Right expression pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    And(Expr *l, Expr *r) : Binary(l, r, "AND") {}
};

/**
 * @class Or
 * @brief AST node for logical OR operation (`||`).
 */
class Or : public Binary {
  public:
    /**
     * @brief Constructs a Logical OR expression node.
     * @param l Left expression pointer.
     * @param r Right expression pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Or(Expr *l, Expr *r) : Binary(l, r, "OR") {}
};

/**
 * @class Identifier
 * @brief AST node representing named variable or symbol identifiers.
 */
class Identifier : public Expr {
  private:
    std::string name;

  public:
    /**
     * @brief Constructs a default anonymous ("lambda") Identifier node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Identifier() : name("") {}

    /**
     * @brief Constructs an Identifier node taking ownership of heap string
     * buffer.
     * @param s Dynamically allocated null-terminated C string. Will be freed
     * via `free()`.
     * @throws None
     * @note Thread Safety: Unsafe if \p s was allocated with non-standard
     * allocator.
     */
    Identifier(char *s) : name(s) {
        free(s);
    }

    /**
     * @brief Constructs an Identifier node from a string literal or const
     * string buffer.
     * @param s Null-terminated C string identifier name.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Identifier(const char *s) : name(s) {}

    /**
     * @brief Pretty-prints identifier name to output stream.
     * @param os Target output stream.
     * @return ostream& Reference to output stream.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return os << "(ID " << name << ")"; };
};

/**
 * @class Number
 * @brief AST node representing integer literal constants.
 */
class Number : public Expr {
  protected:
    int _value; ///< Integer literal value.
  public:
    /**
     * @brief Constructs an Integer Constant node.
     * @param v Integer value.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Number(int v) : _value(v) {}

    /**
     * @brief Pretty-prints integer constant.
     * @param os Output stream.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return os << "(INT " << _value << ")"; }
};

/**
 * @class Boolean
 * @brief AST node representing boolean literal constants (`true`/`false`).
 */
class Boolean : public Number {
  public:
    /**
     * @brief Constructs a Boolean constant node.
     * @param v Boolean truth value.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Boolean(bool v) : Number(v) {}

    /**
     * @brief Pretty-prints boolean constant.
     * @param os Output stream.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        return os << "(BOOL " << _value << ")";
    }
};

/**
 * @class Deref
 * @brief AST node for object member dereferences or field access (`obj.field`).
 */
class Deref : public Expr {
  private:
    Expr *expr;
    std::string field_name;

  public:
    /**
     * @brief Constructs Deref node taking ownership of a dynamically allocated
     * C string.
     * @param e Target base object expression pointer.
     * @param f Dynamic C string field name (freed with `free()`).
     * @throws None
     * @note Thread Safety: Unsafe if string allocator mismatches `free()`.
     */
    Deref(Expr *e, char *f) : expr(e), field_name(f) {
        free(f);
    }

    /**
     * @brief Constructs Deref node from string reference.
     * @param e Target base object expression pointer.
     * @param f Member identifier name.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Deref(Expr *e, const std::string &f) : expr(e), field_name(f) {}

    ~Deref() {
        delete expr;
    }

    /**
     * @brief Pretty-prints member access syntax.
     * @param os Target output stream.
     * @return ostream& Reference to output stream.
     * @throws std::ios_base::failure On write failure.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        os << "(DEREF ";
        return expr->print(os) << " with fieldName " << field_name << ")";
    }
};

/**
 * @class ArrayIndex
 * @brief AST node for array indexing operations (`arr[index]`).
 */
class ArrayIndex : public Expr {
  private:
    Expr *arr;
    Expr *idx;

  public:
    /**
     * @brief Constructs Array Index expression node.
     * @param a Base array target expression.
     * @param i Index offset expression.
     * @throws None
     * @note Thread Safety: Safe.
     */
    ArrayIndex(Expr *a, Expr *i) : arr(a), idx(i) {}

    ~ArrayIndex() {
        delete arr;
        delete idx;
    }

    /**
     * @brief Pretty-prints array subscript expression.
     * @param os Output stream target.
     * @return ostream& Reference to output stream.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        os << "(INDEX ";
        arr->print(os) << "[";
        return idx->print(os) << "] )";
    }
};

template <typename T>
void free_list(std::list<T*> *items) {
    for (T* item : *items) {
        delete item;
    }
    delete items;
}

/**
 * @class MthCall
 * @brief AST node representing method call invocations (`callee(args...)`).
 */
class MthCall : public Expr {
  private:
    Expr *method;
    std::list<Expr *> *args;

  public:
    /**
     * @brief Constructs Method Call node, taking ownership of argument list
     * allocation.
     * @param c Callee target expression node pointer.
     * @param la Dynamic pointer to argument expressions list (deleted after
     * copying).
     * @throws std::bad_alloc If dynamic allocations fail.
     * @note Thread Safety: Unsafe.
     */
    MthCall(Expr *c, std::list<Expr *> *la) : method(c), args(la) {}

    /**
     * @brief Destructor for MthCall node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    ~MthCall() {
        delete method;
        free_list(args);
    }

    /**
     * @brief Pretty-prints method invocation.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        method->print(os) << "(";
        for (Expr *arg : *args) {
            arg->print(os) << " ";
        }
        return os << ")";
    }
};

/**
 * @class InstantiateObject
 * @brief AST node for object constructor instantiation (`new
 * ClassName(args...)`).
 */
class InstantiateObject : public Expr {
  private:
    Identifier *id;
    std::list<Expr *> *args;

  public:
    /**
     * @brief Constructs an InstantiateObject node, taking ownership of argument
     * list allocation.
     * @param cl Target class identifier pointer.
     * @param la Pointer to dynamic argument list container (deleted after
     * assignment).
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    InstantiateObject(Identifier *cl, std::list<Expr *> *la)
        : id(cl), args(la) {}

    /**
     * @brief Destructor for InstantiateObject node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    ~InstantiateObject() {
        delete id;
        free_list(args);
    }

    /**
     * @brief Pretty-prints instantiation expression.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write failure.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        os << "(NEW ";
        id->print(os) << "(";
        for (Expr *arg : *args) {
            arg->print(os) << ",";
        }
        return os << ") )";
    }
};

/**
 * @class Type
 * @brief AST base class representing type specifiers.
 */
class Type : public Node {
  public:
    /**
     * @brief Default constructor for Type node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Type() {}

    /**
     * @brief Pretty-prints type node representation.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return os; }
};

/**
 * @class InstantiateArray
 * @brief AST node for array heap allocation (`new Type[size]`).
 */
class InstantiateArray : public Expr {
  private:
    Type *type;
    Expr *size;

  public:
    /**
     * @brief Constructs InstantiateArray node.
     * @param t Element type pointer.
     * @param actual Dimension expression pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    InstantiateArray(Type *t, Expr *actual) : type(t), size(actual) {}

    /**
     * @brief Destructor for InstantiateArray node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    ~InstantiateArray() {
        delete type;
        delete size;
    }

    /**
     * @brief Pretty-prints array allocation.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    // (NEW int [(INT 16)] );
    ostream &print(ostream &os) const override {
        os << "(NEW ";
        type->print(os) << " [";
        return size->print(os) << "] )";
    }
};

/**
 * @class Decl
 * @brief Base class for declarations (variables, parameters, methods, classes).
 */
class Decl : public Node {
  public:
    /**
     * @brief Default constructor for Decl node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Decl() {}

    /**
     * @brief Pretty-prints declaration node.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return os; }
};

/**
 * @class Class
 * @brief Abstract base node for class definitions.
 */
class Class : public Node {
  public:
    /**
     * @brief Default constructor for Class base node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Class() {}

    /**
     * @brief Pretty-prints class node.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return os; }
};

/**
 * @class Stmt
 * @brief Abstract base node for statements in execution blocks.
 */
class Stmt : public Node {
  public:
    /**
     * @brief Default constructor for Stmt node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Stmt() {}

    /**
     * @brief Pretty-prints statement node.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return os; }
};

/**
 * @class TypeInt
 * @brief AST node representing primitive `int` type.
 */
class TypeInt : public Type {
  public:
    /**
     * @brief Default constructor for TypeInt.
     * @throws None
     * @note Thread Safety: Safe.
     */
    TypeInt() {}

    /**
     * @brief Pretty-prints primitive type keyword.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return os << "int"; }
};

/**
 * @class TypeBool
 * @brief AST node representing primitive `bool` type.
 */
class TypeBool : public Type {
  public:
    /**
     * @brief Default constructor for TypeBool.
     * @throws None
     * @note Thread Safety: Safe.
     */
    TypeBool() {}

    /**
     * @brief Pretty-prints primitive type keyword.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return os << "bool"; }
};

/**
 * @class TypeVoid
 * @brief AST node representing primitive `void` type.
 */
class TypeVoid : public Type {
  public:
    /**
     * @brief Default constructor for TypeVoid.
     * @throws None
     * @note Thread Safety: Safe.
     */
    TypeVoid() {}

    /**
     * @brief Pretty-prints primitive type keyword.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return os << "void"; }
};

/**
 * @class TypeClass
 * @brief AST node representing user-defined class reference types.
 */
class TypeClass : public Type {
  private:
    Identifier *class_name;

  public:
    /**
     * @brief Constructs TypeClass node.
     * @param cn Identifier node pointer for the target class name.
     * @throws None
     * @note Thread Safety: Safe.
     */
    TypeClass(Identifier *cn) : class_name(cn) {}

    ~TypeClass() {
        delete class_name;
    }

    /**
     * @brief Pretty-prints reference type format.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    // (CLASSREF (ID Animal))
    ostream &print(ostream &os) const override {
      os << "(CLASSREF ";
      class_name->print(os);
      return os << ")";
    }
};

/**
 * @class TypeArray
 * @brief AST node representing array types (`Type[]`).
 */
class TypeArray : public Type {
  private:
    Type *type;

  public:
    /**
     * @brief Constructs TypeArray node.
     * @param t Target element type node pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    TypeArray(Type *t) : type(t) {}

    ~TypeArray() {
        delete type;
    }

    /**
     * @brief Pretty-prints array type representation.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    // (type array of int) : (ID t);
    ostream &print(ostream &os) const override {
        os << "(type array of ";
        return type->print(os) << ")";
    }
};

/**
 * @class StmtExpr
 * @brief AST statement wrapper for expressions (`expr;`).
 */
class StmtExpr : public Stmt {
  private:
    Expr *expr;

  public:
    /**
     * @brief Constructs StmtExpr wrapper node.
     * @param e Target expression pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    StmtExpr(Expr *e) : expr(e) {}

    ~StmtExpr() {
        delete expr;
    }

    /**
     * @brief Pretty-prints statement expression.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override { return expr->print(os) << ";"; }
};

/**
 * @class StmtLocalDecl
 * @brief AST node for local variable declarations within statement blocks.
 */
class StmtLocalDecl : public Stmt {
  private:
    Type *type;
    Identifier *id;

  public:
    /**
     * @brief Constructs StmtLocalDecl node.
     * @param t Type specifier node.
     * @param id Identifier name node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    StmtLocalDecl(Type *t, Identifier *id_) : type(t), id(id_) {}

    ~StmtLocalDecl() {
        delete type;
        delete id;
    }

    /**
     * @brief Pretty-prints variable declaration.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    // int : (ID x);
    ostream &print(ostream &os) const override {
        type->print(os) << " : ";
        return id->print(os) << ";";
    }
};

/**
 * @class StmtAssign
 * @brief AST node for assignment statements (`lvalue = expr;`).
 */
class StmtAssign : public Stmt {
  private:
    Expr *lvalue;
    Expr *expr;

  public:
    /**
     * @brief Constructs Assignment statement node.
     * @param l Target lvalue expression pointer.
     * @param e Source value expression pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    StmtAssign(Expr *l, Expr *e) : lvalue(l), expr(e) {}

    ~StmtAssign() {
        delete lvalue;
        delete expr;
    }

    /**
     * @brief Pretty-prints assignment statement.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        lvalue->print(os) << " ASSIGN ";
        return expr->print(os) << ";";
    }
};

/**
 * @class Block
 * @brief AST node for compound statement blocks (`{ stmts... }`).
 */
class Block : public Stmt {
  private:
    std::list<AST::Stmt *> *statements;

  public:
    /**
     * @brief Constructs Block node, taking ownership of list allocation
     * wrapper.
     * @param sList Dynamic pointer to statement pointer list (deleted after
     * assignment).
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    Block(std::list<AST::Stmt *> *sList) : statements(sList) {}

    ~Block() {
        free_list(statements);
    }

    /**
     * @brief Pretty-prints braced statement block.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        os << "{";
        for (Stmt *statement : *statements) {
            statement->print(os) << "\n";
        }
        return os << "}";
    }
};

/**
 * @class While
 * @brief AST node for while loop statements (`while (cond) body`).
 */
class While : public Stmt {
  private:
    Expr *cond;
    Stmt *body;

  public:
    /**
     * @brief Constructs While loop AST node.
     * @param e Condition expression pointer.
     * @param b Body statement pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    While(Expr *e, Stmt *b) : cond(e), body(b) {}

    ~While() {
        delete cond;
        delete body;
    }

    /**
     * @brief Pretty-prints while loop.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        os << "while (";
        cond->print(os) << ")\n";
        return body->print(os);
    }
};

/**
 * @class IfTE
 * @brief AST node for conditional If-Then-Else control flow statements.
 */
class IfTE : public Stmt {
  private:
    Expr *cond;
    Stmt *then;
    Stmt *elseb;

  public:
    /**
     * @brief Constructs IfTE node.
     * @param cond Condition expression pointer.
     * @param tBlock True block statement pointer.
     * @param eBlock False block statement pointer.
     * @throws None
     * @note Thread Safety: Safe.
     */
    IfTE(Expr *cond_, Stmt *then_, Stmt *elseb_)
        : cond(cond_), then(then_), elseb(elseb_) {}

    /**
     * @brief Destructor for IfTE node.
     * @throws None
     * @note Thread Safety: Safe.
     */
    ~IfTE() {
        delete cond;
        delete then;
        delete elseb;
    }

    /**
     * @brief Pretty-prints if-then-else construct.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write failure.
     * @note Thread Safety: Unsafe.
     */
    // {if (((ID n) EQ (INT 0)))
    // then return (INT 1);
    // else {return ((ID n) MUL (DEREF (ID this) with fieldName fact)(((ID n)
    // SUB (INT 1)) ));
    ostream &print(ostream &os) const override {
        os << "if (";
        cond->print(os) << ")\nthen ";
        then->print(os);
        if (elseb == nullptr) {
            return os;
        }
        os << "\nelse ";
        return elseb->print(os);
    }
};

/**
 * @class Return
 * @brief AST node for function or method return statements (`return expr;`).
 */
class Return : public Stmt {
  private:
    Expr *expr;

  public:
    /**
     * @brief Constructs Return statement node.
     * @param e Expression pointer representing return value.
     * @throws None
     * @note Thread Safety: Safe.
     */
    Return(Expr *e) : expr(e) {}

    ~Return() {
        delete expr;
    }

    /**
     * @brief Pretty-prints return statement.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write failure.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        os << "return ";
        return expr->print(os) << ';';
    }
};

/**
 * @class Formal
 * @brief AST node representing formal method parameter declarations.
 */
class Formal : public Decl {
  private:
    Type *type;
    const char *id;

  public:
    /**
     * @brief Constructs Formal parameter declaration taking ownership of
     * dynamic C string.
     * @param ty Parameter type node pointer.
     * @param id Dynamic C string identifier (freed via `free()`).
     * @throws None
     * @note Thread Safety: Unsafe if string allocator mismatches `free()`.
     */
    Formal(Type *ty, char *id_) : type(ty), id(id_) {}

    ~Formal() {
        delete type;
        free(const_cast<char*>(id));
    }

    /**
     * @brief Pretty-prints formal parameter definition.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    // <formal int : n>
    ostream &print(ostream &os) const override {
        os << "<formal ";
        return type->print(os) << " : " << id << ">";
    }
};

/**
 * @class Attribute
 * @brief AST node for class field or member attribute declarations.
 */
class Attribute : public Decl {
  private:
    Type *type;
    const char *id;

  public:
    /**
     * @brief Constructs Attribute field declaration taking ownership of dynamic
     * C string.
     * @param ty Field type node pointer.
     * @param id Dynamic C string identifier (freed via `free()`).
     * @throws None
     * @note Thread Safety: Unsafe if string allocator mismatches `free()`.
     */
    Attribute(Type *ty, char *id_) : type(ty), id(id_) {}

    ~Attribute() {
        delete type;
        free(const_cast<char*>(id));
    }

    /**
     * @brief Pretty-prints attribute member declaration.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    // <attribute int : _x>
    ostream &print(ostream &os) const override {
        os << "<attribute ";
        return type->print(os) << " : " << id << ">";
    }
};

/**
 * @class Method
 * @brief AST node representing class method declarations and definitions.
 */
class Method : public Decl {
  private:
    Type *type;
    const char *name;
    std::list<Decl *> *formals;
    Stmt *body;

  public:
    /**
     * @brief Constructs Method declaration taking ownership of dynamic C string
     * and list allocation.
     * @param t Return type node pointer.
     * @param id Dynamic C string name (freed via `free()`).
     * @param f Dynamic pointer to formal parameters list (deleted after
     * copying).
     * @param body Method statement body pointer.
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    Method(Type *t, char *id, std::list<Decl *> *f, Stmt *body_)
        : type(t), name(id), formals(f), body(body_) {}

    ~Method() {
        delete type;
        free(const_cast<char*>(name));
        free_list(formals);
        delete body;
    }

    /**
     * @brief Pretty-prints method definition with signature and body.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    // <method int binSearch(<formal (type array of int) : t>,<formal int :
    // l>,<formal int : k>)
    ostream &print(ostream &os) const override {
        os << "<method ";
        type->print(os) << " " << name << "(";
        for (auto it = formals->begin(); it != formals->end(); ++it) {
            (*it)->print(os);
            if (std::next(it) != formals->end()) {
              os << ',';
            }
        }
        os << ")\n";
        return body->print(os) << "\n>";
    }
};

/**
 * @class Constructor
 * @brief AST node representing class object constructors.
 */
class Constructor : public Decl {
  private:
    const char *name;
    std::list<Decl *> *formals;
    Stmt *body;

  public:
    /**
     * @brief Constructs Constructor node taking ownership of dynamic memory
     * buffers.
     * @param id Dynamic C string identifier (freed via `free()`).
     * @param f Dynamic parameter list pointer (deleted after copying).
     * @param body Body statement block pointer.
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    Constructor(char *id, std::list<Decl *> *f, Stmt *body_)
        : name(id), formals(f), body(body_) {}

    ~Constructor() {
        free(const_cast<char*>(name));
        free_list(formals);
        delete body;
    }

    /**
     * @brief Pretty-prints constructor definition.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write failure.
     * @note Thread Safety: Unsafe.
     */
    // <constructor Foo(<formal int : x>,)
    // {(ID _x) ASSIGN (ID x);
    // (ID _y) ASSIGN (INT 0);
    // }
    // >
    ostream &print(ostream &os) const override {
        os << "<constructor " << name << "(";
        for (Decl *formal : *formals) {
            formal->print(os) << ",";
        }
        os << ")\n";
        return body->print(os) << "\n>";
    }
};

/**
 * @class BClass
 * @brief AST node representing a Base (standalone) Class definition.
 */
class BClass : public Class {
  protected:
    const char* name;
    std::list<Decl *> *decls;

  public:
    /**
     * @brief Constructs Base Class definition node, taking ownership of dynamic
     * memory buffers.
     * @param id Dynamic C string class name (freed via `free()`).
     * @param d Dynamic list of member declarations (deleted after copying).
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    BClass(char *id, std::list<Decl *> *d) : name(id), decls(d) {}

    ~BClass() {
        free(const_cast<char*>(name));
        free_list(decls);
    }

    /**
     * @brief Pretty-prints base class definition.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write failure.
     * @note Thread Safety: Unsafe.
     */
    // class Foo{
    // <method int fact(<formal int : n>)
    // {return (INT 0);
    // }
    // >
    // }
    ostream &print(ostream &os) const override {
        os << "class " << name << "{\n";
        for (Decl *decl : *decls) {
            decl->print(os) << "\n";
        }
        return os << "}\n";
    }
};

/**
 * @class DClass
 * @brief AST node representing Derived (inherited) Class definitions (`class A
 * extends B`).
 */
class DClass : public BClass {
  private:
    const char* parent;

  public:
    /**
     * @brief Constructs Derived Class definition taking ownership of dynamic
     * memory buffers.
     * @param id Dynamic C string class name (freed via `free()`).
     * @param par Dynamic C string parent class name (freed via `free()`).
     * @param d Dynamic list of member declarations (deleted after copying).
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    DClass(char *id, char *par, std::list<Decl *> *d)
        : BClass(id, d), parent(par) {}

    ~DClass() {
        free(const_cast<char*>(parent));
    }

    /**
     * @brief Pretty-prints derived class definition.
     * @param os Output stream target.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write failure.
     * @note Thread Safety: Unsafe.
     */
    // class Dog extends Animal{
    // <attribute int : _name>
    // }
    ostream &print(ostream &os) const override {
        os << "class " << name << " extends " << parent << "{\n";
        for (Decl *decl : *decls) {
            decl->print(os) << "\n";
        }
        return os << "}\n";
    }
};

/**
 * @class Program
 * @brief Root AST node representing a complete program unit.
 */
class Program : public Decl {
  private:
    std::list<Class *> *classes;

  public:
    /**
     * @brief Constructs Program root AST node taking ownership of class list
     * allocation.
     * @param c Dynamic pointer to class list container (deleted after copying).
     * @throws None
     * @note Thread Safety: Unsafe.
     */
    Program(std::list<Class *> *c) : classes(c) {}

    ~Program() {
        free_list(classes);
    }

    /**
     * @brief Pretty-prints whole program AST.
     * @param os Target output stream.
     * @return ostream& Output stream reference.
     * @throws std::ios_base::failure On write error.
     * @note Thread Safety: Unsafe.
     */
    ostream &print(ostream &os) const override {
        for (Class *c : *classes) {
            c->print(os);
        }
        return os;
    }
};
}; // namespace AST

#endif
