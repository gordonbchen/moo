#ifndef __AST_H
#define __AST_H

#include <iostream>
#include <list>
#include <string>

namespace AST {
using namespace std;


class Node {
  public:
    Node() {}

    virtual ~Node() {}

    virtual ostream &print(ostream &os) const = 0;
};


class Expr : public Node {
  public:
    Expr() : Node() {}
};

class Unary : public Expr {
  private:
    Expr *right;
    const char *op_str;

  public:
    Unary(Expr *right_, const char *op_str_) : right(right_), op_str(op_str_) {}

    ~Unary() override { delete right; }

    ostream &print(ostream &os) const override {
        os << "( " << op_str << ' ';
        return right->print(os) << ")";
    };
};

class Opposite : public Unary {
  public:
    Opposite(Expr *expr_) : Unary(expr_, "-") {}
};

class Not : public Unary {
  private:
    Expr *expr;

  public:
    Not(Expr *expr_) : Unary(expr_, "NOT") {}
};


class Binary : public Expr {
  private:
    Expr *left;
    Expr *right;
    const char *op_str;

  public:
    Binary(Expr *left_, Expr *right_, const char *op_str_)
        : left(left_), right(right_), op_str(op_str_) {}

    ~Binary() override {
        delete left;
        delete right;
    }

    ostream &print(ostream &os) const override {
        os << "(";
        left->print(os) << ' ' << op_str << ' ';
        return right->print(os) << ")";
    }
};

class Add : public Binary {
  public:
    Add(Expr *l, Expr *r) : Binary(l, r, "ADD") {}
};

class Sub : public Binary {
  public:
    Sub(Expr *l, Expr *r) : Binary(l, r, "SUB") {}
};

class Mul : public Binary {
  public:
    Mul(Expr *l, Expr *r) : Binary(l, r, "MUL") {}
};

class Div : public Binary {
  public:
    Div(Expr *l, Expr *r) : Binary(l, r, "DIV") {}
};

class Relational : public Binary {
  public:
    Relational(Expr *l, Expr *r, const char *op_str) : Binary(l, r, op_str) {}
};

class LThen : public Relational {
  public:
    LThen(Expr *l, Expr *r) : Relational(l, r, "LT") {}
};

class LEThen : public Relational {
  public:
    LEThen(Expr *l, Expr *r) : Relational(l, r, "LEQ") {}
};

class GThen : public Relational {
  public:
    GThen(Expr *l, Expr *r) : Relational(l, r, "GT") {}
};

class GEThen : public Relational {
  public:
    GEThen(Expr *l, Expr *r) : Relational(l, r, "GEQ") {}
};

class Equal : public Relational {
  public:
    Equal(Expr *l, Expr *r) : Relational(l, r, "EQ") {}
};

class NEqual : public Relational {
  public:
    NEqual(Expr *l, Expr *r) : Relational(l, r, "NEQ") {}
};

class And : public Binary {
  public:
    And(Expr *l, Expr *r) : Binary(l, r, "AND") {}
};

class Or : public Binary {
  public:
    Or(Expr *l, Expr *r) : Binary(l, r, "OR") {}
};


class Identifier : public Expr {
  private:
    std::string name;

  public:
    Identifier() : name("") {}

    Identifier(char *s) : name(s) { free(s); }

    Identifier(const char *s) : name(s) {}

    ostream &print(ostream &os) const override {
        return os << "(ID " << name << ")";
    };
};

class Number : public Expr {
  protected:
    int _value;

  public:
    Number(int v) : _value(v) {}

    ostream &print(ostream &os) const override {
        return os << "(INT " << _value << ")";
    }
};

class Boolean : public Number {
  public:
    Boolean(bool v) : Number(v) {}

    ostream &print(ostream &os) const override {
        return os << "(BOOL " << _value << ")";
    }
};


class Apply : public Expr {
  private:
    Expr *func;
    Expr *arg;

  public:
    Apply(Expr *func_, Expr *arg_) : func(func_), arg(arg_) {}

    ~Apply() {
        delete func;
        delete arg;
    }

    ostream &print(ostream &os) const override {
        os << "Apply(";
        func->print(os) << ", ";
        return arg->print(os) << ')';
    }
};

template <typename T> void free_list(std::list<T *> *items) {
    for (T *item : *items) {
        delete item;
    }
    delete items;
}

class Block : public Expr {
  private:
    std::list<Statement*> statements;
    Expr *expr;

  public:
    Block(std::list<Statement*> statements_, Expr *expr_) : statements(statements_), expr(expr_) {}

    ~Block() {
        free_list(statements);
        delete expr;
    }

    ostream &print(ostream &os) const override {
        os << "{\n";
        for (Statement* s : statements) {
            s->print(os) << '\n';
        }
        return expr->print(os) << "\n}";
    }
};


class Type : public Node {
  public:
    Type() {}

    ostream &print(ostream &os) const override { return os; }
};

class TypeInt : public Type {
  public:
    TypeInt() {}

    ostream &print(ostream &os) const override { return os << "int"; }
};

class TypeBool : public Type {
  public:
    TypeBool() {}

    ostream &print(ostream &os) const override { return os << "bool"; }
};

class TypeUnit : public Type {
  public:
    TypeUnit() {}

    ostream &print(ostream &os) const override { return os << "unit"; }
};

class TypeFunc : public Type {
  private:
    Type *left;
    Type *right;

  public:
    TypeFunc(Type *left_, Type *right_) : left(left_), right(right_) {}

    ostream &print(ostream &os) const override {
        os << '(';
        left->print(os) << ' -> ';
        return right->print(os) << ')';
    }
};


class Decl : public Node {
  public:
    Decl() {}

    ostream &print(ostream &os) const override { return os; }
};

class Stmt : public Node {
  public:
    Stmt() {}

    ostream &print(ostream &os) const override { return os; }
};

class StmtExpr : public Stmt {
  private:
    Expr *expr;

  public:
    StmtExpr(Expr *e) : expr(e) {}

    ~StmtExpr() { delete expr; }

    ostream &print(ostream &os) const override {
        return expr->print(os) << ";";
    }
};

class StmtLocalDecl : public Stmt {
  private:
    Type *type;
    Identifier *id;

  public:
    StmtLocalDecl(Type *t, Identifier *id_) : type(t), id(id_) {}

    ~StmtLocalDecl() {
        delete type;
        delete id;
    }

    ostream &print(ostream &os) const override {
        type->print(os) << " : ";
        return id->print(os) << ";";
    }
};

class StmtAssign : public Stmt {
  private:
    Expr *lvalue;
    Expr *expr;

  public:
    StmtAssign(Expr *l, Expr *e) : lvalue(l), expr(e) {}

    ~StmtAssign() {
        delete lvalue;
        delete expr;
    }

    ostream &print(ostream &os) const override {
        lvalue->print(os) << " ASSIGN ";
        return expr->print(os) << ";";
    }
};

class Block : public Stmt {
  private:
    std::list<AST::Stmt *> *statements;

  public:
    Block(std::list<AST::Stmt *> *sList) : statements(sList) {}

    ~Block() { free_list(statements); }

    ostream &print(ostream &os) const override {
        os << "{";
        for (Stmt *statement : *statements) {
            statement->print(os) << "\n";
        }
        return os << "}";
    }
};

class While : public Stmt {
  private:
    Expr *cond;
    Stmt *body;

  public:
    While(Expr *e, Stmt *b) : cond(e), body(b) {}

    ~While() {
        delete cond;
        delete body;
    }

    ostream &print(ostream &os) const override {
        os << "while (";
        cond->print(os) << ")\n";
        return body->print(os);
    }
};

class IfTE : public Stmt {
  private:
    Expr *cond;
    Stmt *then;
    Stmt *elseb;

  public:
    IfTE(Expr *cond_, Stmt *then_, Stmt *elseb_)
        : cond(cond_), then(then_), elseb(elseb_) {}

    ~IfTE() {
        delete cond;
        delete then;
        delete elseb;
    }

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

class Return : public Stmt {
  private:
    Expr *expr;

  public:
    Return(Expr *e) : expr(e) {}

    ~Return() { delete expr; }

    ostream &print(ostream &os) const override {
        os << "return ";
        return expr->print(os) << ';';
    }
};

class Formal : public Decl {
  private:
    Type *type;
    const char *id;

  public:
    Formal(Type *ty, char *id_) : type(ty), id(id_) {}

    ~Formal() {
        delete type;
        free(const_cast<char *>(id));
    }

    ostream &print(ostream &os) const override {
        os << "<formal ";
        return type->print(os) << " : " << id << ">";
    }
};

class Attribute : public Decl {
  private:
    Type *type;
    const char *id;

  public:
    Attribute(Type *ty, char *id_) : type(ty), id(id_) {}

    ~Attribute() {
        delete type;
        free(const_cast<char *>(id));
    }

    ostream &print(ostream &os) const override {
        os << "<attribute ";
        return type->print(os) << " : " << id << ">";
    }
};

class Method : public Decl {
  private:
    Type *type;
    const char *name;
    std::list<Decl *> *formals;
    Stmt *body;

  public:
    Method(Type *t, char *id, std::list<Decl *> *f, Stmt *body_)
        : type(t), name(id), formals(f), body(body_) {}

    ~Method() {
        delete type;
        free(const_cast<char *>(name));
        free_list(formals);
        delete body;
    }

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

class Constructor : public Decl {
  private:
    const char *name;
    std::list<Decl *> *formals;
    Stmt *body;

  public:
    Constructor(char *id, std::list<Decl *> *f, Stmt *body_)
        : name(id), formals(f), body(body_) {}

    ~Constructor() {
        free(const_cast<char *>(name));
        free_list(formals);
        delete body;
    }

    ostream &print(ostream &os) const override {
        os << "<constructor " << name << "(";
        for (Decl *formal : *formals) {
            formal->print(os) << ",";
        }
        os << ")\n";
        return body->print(os) << "\n>";
    }
};

class BClass : public Class {
  protected:
    const char *name;
    std::list<Decl *> *decls;

  public:
    BClass(char *id, std::list<Decl *> *d) : name(id), decls(d) {}

    ~BClass() {
        free(const_cast<char *>(name));
        free_list(decls);
    }

    ostream &print(ostream &os) const override {
        os << "class " << name << "{\n";
        for (Decl *decl : *decls) {
            decl->print(os) << "\n";
        }
        return os << "}\n";
    }
};

class DClass : public BClass {
  private:
    const char *parent;

  public:
    DClass(char *id, char *par, std::list<Decl *> *d)
        : BClass(id, d), parent(par) {}

    ~DClass() { free(const_cast<char *>(parent)); }

    ostream &print(ostream &os) const override {
        os << "class " << name << " extends " << parent << "{\n";
        for (Decl *decl : *decls) {
            decl->print(os) << "\n";
        }
        return os << "}\n";
    }
};

class Program : public Decl {
  private:
    std::list<Class *> *classes;

  public:
    Program(std::list<Class *> *c) : classes(c) {}

    ~Program() { free_list(classes); }

    ostream &print(ostream &os) const override {
        for (Class *c : *classes) {
            c->print(os);
        }
        return os;
    }
};
}; // namespace AST

#endif
