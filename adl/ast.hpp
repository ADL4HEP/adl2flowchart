#ifndef AST_H
#define AST_H

#include <iostream>
#include <cstdlib>
#include <string>
#include <cstdarg>
#include <vector>
#include <typeinfo>
#include <cmath>    // for nan()

namespace adl {
  typedef std::string Op;
  typedef std::string Token;
  typedef std::vector<Expr*> ExprVector;
  int incrementCounter();

  std::string toupper(std::string s);
  std::string tolower(std::string s);

  class Expr {
  public:
    virtual ~Expr() {}
    virtual Expr* clone() = 0;
    virtual Expr* clone(int c) = 0;
    virtual double value() = 0;
    virtual Token getToken() = 0;
    virtual std::string getId() = 0;
    virtual int getUId() = 0;
    void incrementUId() { uid++; }

    int uid;
    Token tok;
  }; // end Expr class

  class BinNode : public Expr {
  public:
    BinNode() {
      lhs = NULL;
      rhs = NULL;
    }

    BinNode(BinNode &be) {
      lhs = be.lhs->clone();
      rhs = be.rhs->clone();
      op = be.getOp();
      tok = be.getToken();
      uid = be.getUId();
    }

    BinNode(BinNode &be, int _uid) {
      lhs = be.lhs->clone();
      rhs = be.rhs->clone();
      op = be.getOp();
      tok = be.getToken();
      uid = _uid;
    }

    BinNode(int _uid, Token t, Expr* _lhs, Op o, Expr* _rhs) {
      lhs = _lhs->clone();
      rhs = _rhs->clone();
      op = o;
      tok = t;
      uid = _uid;
    }

    ~BinNode() {
      clear();
    }

    void clear() {
      delete lhs;
      delete rhs;
    }

    Expr* clone() {
      return new BinNode(*this);
    }

    Expr* clone(int c) {
      Expr* on = new BinNode(*this);
      on->uid = c;
      lhs = lhs->clone(incrementCounter());
      rhs = rhs->clone(incrementCounter());
      return on;
    }

    Op getOp() { return op; }

    Expr* getLHS() { return lhs; }
    Expr* getRHS() { return rhs; }

    Token getToken() { return tok; }

    std::string getId() { return ""; }
    int getUId() { return uid; }

    BinNode& operator=(BinNode& be) {
      if(&be != this) {
        clear();
      }
      lhs = be.lhs->clone();
      rhs = be.rhs->clone();
      op = be.getOp();
      uid = be.getUId();
      return *this;
    }

    double value() {
      if((lhs->getToken() == "INT" && rhs->getToken() == "INT")
          || (lhs->getToken() == "REAL" && rhs->getToken() == "REAL")) {
        if(op == "+") return lhs->value() + rhs->value();
        if(op == "-") return lhs->value() - rhs->value();
        if(op == "*") return lhs->value() * rhs->value();
        if(op == "/" || op == "div") return lhs->value() / rhs->value();
      }
      return std::nan(""); // this is not a good thing to do...
    }

  private:
    Expr* lhs;
    Expr* rhs;
    Op op;
  }; // end BinNode class

  class NumNode : public Expr {
  public:
    NumNode(int _id, Token t, double v) : val(v) { uid = _id; tok = t; }
    NumNode(const NumNode& ne) {
      val = ne.val;
      tok = ne.tok;
      uid = ne.uid;
    }
    NumNode(const NumNode& ne, int _uid) {
      val = ne.val;
      tok = ne.tok;
      uid = _uid;
    }

    NumNode& operator=(NumNode& ne) {
      if(&ne != this) { val = ne.val; return *this;}
      return *this;
    }

    Expr* clone() {
      return new NumNode(*this);
    }

    Expr* clone(int c) {
      Expr* on = new NumNode(*this);
      on->uid = c;
      return on;
    }

    double value() {
      return val;
    }

    Token getToken() { return tok; }

    std::string getId() { return std::to_string(val); }
    int getUId() { return uid; }

  private:
    double val;
  }; // end NumNode class

  class VarNode : public Expr {
  public:
    VarNode(int _uid, Token t, std::string _id, std::string al="",
            std::string dp="", std::vector<int> acc = {}, std::string _type = "")
            : id(_id), alias(al), dotop(dp), type(_type)
    {
      uid = _uid;
      tok = t;
      accessor = acc;
      // if(acc.size() == 0) accessor.push_back(6213);
    }
    VarNode(const VarNode& vn) {
      val = vn.val;
      id = vn.id;
      alias = vn.alias;
      dotop = vn.dotop;
      tok = vn.tok;
      uid = vn.uid;
      type = vn.type;
      accessor = vn.accessor;
    }

    VarNode(const VarNode& vn, int _uid) {
      val = vn.val;
      id = vn.id;
      alias = vn.alias;
      dotop = vn.dotop;
      tok = vn.tok;
      uid = _uid;
      type = vn.type;
      accessor = vn.accessor;
    }

    VarNode& operator=(VarNode& vn) {
      val = vn.val;
      id = vn.id;
      alias = vn.alias;
      dotop = vn.dotop;
      tok = vn.tok;
      uid = vn.uid;
      type = vn.type;
      accessor = vn.accessor;
      return *this;
    }

    Expr* clone() {
      return new VarNode(*this);
    }

    Expr* clone(int c) {
      Expr* on = new VarNode(*this);
      on->uid = c;
      return on;
    }

    double value() {
      return std::nan("");
    }

    Token getToken() { return tok; }

    std::string getId() { return id; }
    std::string getDotOp() { return dotop; }
    std::string getAlias() { return alias; }
    std::string getType() { return type; }
    int getAccSize() { return accessor.size(); }
    std::vector<int> getAccessor() { return accessor; }
    int getUId() { return uid; }

    void setAlias(std::string al) { alias = al; }
    void setType(std::string typ) {
      if(type == "OBJECT" || type == "") {
        type = typ;
      }
    }

  private:
    int val;
    std::string id;
    std::string alias;
    std::string dotop;
    std::string type;
    std::vector<int> accessor;  // a vector to capture ranges.
  }; // end VarNode class

  class FunctionNode : public Expr {
  public:
    FunctionNode(int _uid, Token t, Expr* _id, ExprVector _params, std::string ft = "")
                  : id(_id), params(_params) { uid = _uid; tok = t; funcType = ft; }

    FunctionNode(const FunctionNode& fn) {
      tok = fn.tok;
      id = fn.id;
      params = fn.params;
      funcType = fn.funcType;
      uid = fn.uid;
    }

    FunctionNode(const FunctionNode& fn, int _uid) {
      tok = fn.tok;
      id = fn.id;
      params = fn.params;
      funcType = fn.funcType;
      uid = _uid;
    }

    Token getToken() { return tok; }

    Expr* clone() {
      return new FunctionNode(*this);
    }

    Expr* clone(int c) {
      Expr* on = new FunctionNode(*this);
      on->uid = c;
      return on;
    }

    double value() {
      return std::nan("");
    }

    Expr* getVar() { return id; }
    std::string getId() { return id->getId(); }
    int getUId() { return uid; }
    ExprVector getParams() { return params; }

  private:
    Expr* id;
    ExprVector params;
    std::string funcType;
  }; // end class FunctionNode

  class DefineNode : public Expr {
  public:
    DefineNode(int _uid, Token t, Expr* vd, Expr* bdy) {
      uid = _uid;
      tok = t;
      varDecl = vd;
      body = bdy;
    }

    DefineNode(DefineNode& dn) {
      tok = dn.tok;
      varDecl = dn.varDecl;
      body = dn.body;
      uid = dn.uid;
    }

    DefineNode(DefineNode& dn, int _uid) {
      tok = dn.tok;
      varDecl = dn.varDecl;
      body = dn.body;
      uid = _uid;
    }

    DefineNode& operator=(DefineNode& vn) {
      varDecl = vn.varDecl->clone();
      body = vn.body->clone();
      tok = vn.tok;
      uid = vn.uid;
      return *this;
    }

    Expr* clone() {
      return new DefineNode(*this);
    }

    Expr* clone(int c) {
      Expr* on = new DefineNode(*this);
      on->uid = c;
      return on;
    }

    double value() {
      return body->value();
    }

    std::string getId() { return varDecl->getId(); }
    int getUId() { return uid; }

    Token getToken() { return tok; }

    Expr* getVar() { return varDecl; }
    Expr* getBody() { return body; }

    void setType(std::string t) {
      VarNode* vn = static_cast<VarNode*>(varDecl);
      vn->setType(t);
      varDecl = vn->clone();
    }

  private:
    Expr* varDecl;
    Expr* body;
  }; // end class DefineNode

  class astObjectNode : public Expr {
  public:
    astObjectNode(int _uid, Token t, Expr* _id, ExprVector stmt) {
      tok = t;
      id = _id->clone();
      statements = stmt;
      uid = _uid;
    }

    astObjectNode(astObjectNode& on) {
      tok = on.tok;
      id = on.id->clone();
      statements = on.statements;
      uid = on.uid;
    }

    astObjectNode(astObjectNode& on, int _uid) {
      tok = on.tok;
      id = on.id->clone();
      statements = on.statements;
      uid = _uid;
    }

    Expr* clone() { return new astObjectNode(*this); }

    Expr* clone(int c) {
      Expr* on = new astObjectNode(*this);
      on->uid = c;
      return on;
    }

    double value() { return std::nan(""); }

    Token getToken() { return tok; }

    std::string getId() { return id->getId(); }
    int getUId() { return uid; }
    int getVarUId() { return id->getUId(); }
    ExprVector getStatements() { return statements; }
    Expr* getVar() { return id; }
    std::string getType() {
      VarNode* vn = static_cast<VarNode*>(id);
      return vn->getType();
    }

    void setObjectType(std::string t) {
//      VarNode* vn = new VarNode(id->getUId(), id->getToken(), id->getAlias(), id->getDotOp(), id->getAccessor(), id->getType());
      VarNode* vn = static_cast<VarNode*>(id);
      vn->setType(t);
//      delete id;
      id = vn->clone();
    }

  private:
    Expr* id;
    ExprVector statements;
  }; // end astObjectNode class

  class RegionNode : public Expr {
  public:
    RegionNode(int _uid, Token t, Expr* _id, ExprVector stmt) {
      tok = t;
      id = _id->clone();
      statements = stmt;
      uid = _uid;
    }

    RegionNode(RegionNode& rn) {
      tok = rn.tok;
      id = rn.id->clone();
      statements = rn.statements;
      uid = rn.uid;
    }

    RegionNode(RegionNode& rn, int _uid) {
      tok = rn.tok;
      id = rn.id->clone();
      statements = rn.statements;
      uid = _uid;
    }

    Expr* clone() { return new RegionNode(*this); }

    Expr* clone(int c) {
      Expr* rn = new RegionNode(*this);
      rn->uid = c;
      return rn;
    }

    double value() { return std::nan(""); }

    Token getToken() { return tok; }

    std::string getId() { return id->getId(); }
    int getUId() { return uid; }
    int getVarUId() { return id->getUId(); }
    ExprVector getStatements() { return statements; }
    Expr* getVar() { return id; }

  private:
    Expr* id;
    ExprVector statements;
  }; // end RegionNode class

  class CommandNode : public Expr {
  public:
    CommandNode(int _uid, Token t, Expr* cond) {
      t = toupper(t);
      uid = _uid;
      tok = t;
      condition = cond->clone();
    }

    CommandNode(CommandNode& cn) {
      tok = cn.tok;
      uid = cn.uid;
      condition = cn.condition->clone();
    }

    CommandNode(CommandNode& cn, int _uid) {
      tok = cn.tok;
      uid = _uid;
      condition = cn.condition->clone();
    }

    Expr* clone() { return new CommandNode(*this); }

    Expr* clone(int c) {
      Expr* cn = new CommandNode(*this);
      cn->uid = c;
      return cn;
    }

    double value() { return std::nan(""); }

    Token getToken() { return tok; }

    std::string getId() { return ""; }
    int getUId() { return uid; }

    Expr* getCondition() { return condition; }

  private:
    Expr* condition;
  };

  class HistoNode : public Expr {
  public:
    HistoNode(int _uid, Token t, Expr* _id, std::string _desc,
                  ExprVector _params) {
      uid = _uid;
      tok = toupper(t);
      id = _id;
      desc = _desc;
      params = _params;
    }

    HistoNode(HistoNode& hn) {
      uid = hn.uid;
      tok = hn.tok;
      id = hn.id;
      desc = hn.desc;
      params = hn.params;
    }

    HistoNode(HistoNode& hn, int _uid) {
      uid = _uid;
      tok = hn.tok;
      id = hn.id;
      desc = hn.desc;
      params = hn.params;
    }

    Expr* clone() { return new HistoNode(*this); }

    Expr* clone(int c) {
      Expr* hn = new HistoNode(*this);
      hn->uid = c;
      return hn;
    }

    double value() { return std::nan(""); }

    Token getToken() { return tok; }

    std::string getId() { return id->getId(); }
    int getUId() { return uid; }
    std::string getDescription() { return desc; }
    ExprVector getParams() { return params; }

  private:
    Expr* id;
    std::string desc;
    ExprVector params;
  };

  // ---------------------------------------------------------------------------
  //  CompositeNode
  //
  //  Represents a `composite` block:
  //      composite <name>
  //        take <combinator>(coll1 binding1, coll2 binding2, ...)
  //        select/reject ...
  //        object <derived> = <expr over bindings>   (optional)
  //
  //  The combinator is kept as a plain string ("disjoint", "cartesian",
  //  "union", ...).  The bindings field is a list of (collection, alias)
  //  pairs -- alias may be empty when the user does not give one.
  //  The body `statements` vector holds the same CommandNode / DefineNode
  //  kinds a regular block would, in source order.
  // ---------------------------------------------------------------------------
  class CompositeNode : public Expr {
  public:
    struct Binding {
      std::string collection;  // user-supplied collection identifier
      std::string alias;       // "" if no alias was given
    };

    CompositeNode(int _uid, Token t, Expr* _id,
                  std::string _combinator,
                  std::vector<Binding> _bindings,
                  ExprVector _stmts) {
      uid = _uid;
      tok = t;
      id = _id->clone();
      combinator = _combinator;
      bindings = _bindings;
      statements = _stmts;
    }

    CompositeNode(CompositeNode& cn) {
      uid = cn.uid;
      tok = cn.tok;
      id = cn.id->clone();
      combinator = cn.combinator;
      bindings = cn.bindings;
      statements = cn.statements;
    }

    CompositeNode(CompositeNode& cn, int _uid) {
      uid = _uid;
      tok = cn.tok;
      id = cn.id->clone();
      combinator = cn.combinator;
      bindings = cn.bindings;
      statements = cn.statements;
    }

    Expr* clone() { return new CompositeNode(*this); }
    Expr* clone(int c) {
      Expr* cn = new CompositeNode(*this);
      cn->uid = c;
      return cn;
    }

    double value() { return std::nan(""); }
    Token getToken() { return tok; }
    std::string getId() { return id->getId(); }
    int getUId() { return uid; }
    int getVarUId() { return id->getUId(); }

    Expr* getVar() { return id; }
    std::string getCombinator() const { return combinator; }
    const std::vector<Binding>& getBindings() const { return bindings; }
    ExprVector getStatements() { return statements; }

  private:
    Expr* id;
    std::string combinator;
    std::vector<Binding> bindings;
    ExprVector statements;
  }; // end CompositeNode class

  // ---------------------------------------------------------------------------
  //  InfoNode
  //
  //  Represents a single `info <name>` block with a list of (key, value)
  //  pairs.  Values are kept as the raw text between the key and end of
  //  line -- the parser collects the tokens verbatim.  Info blocks carry
  //  metadata only and never participate in selection logic.
  // ---------------------------------------------------------------------------
  class InfoNode : public Expr {
  public:
    struct Field {
      std::string key;
      std::string value;
    };

    InfoNode(int _uid, Token t, std::string _name, std::vector<Field> _fields) {
      uid = _uid;
      tok = t;
      name = _name;
      fields = _fields;
    }

    InfoNode(InfoNode& in) {
      uid = in.uid;
      tok = in.tok;
      name = in.name;
      fields = in.fields;
    }

    InfoNode(InfoNode& in, int _uid) {
      uid = _uid;
      tok = in.tok;
      name = in.name;
      fields = in.fields;
    }

    Expr* clone() { return new InfoNode(*this); }
    Expr* clone(int c) {
      Expr* n = new InfoNode(*this);
      n->uid = c;
      return n;
    }

    double value() { return std::nan(""); }
    Token getToken() { return tok; }
    std::string getId() { return name; }
    int getUId() { return uid; }
    const std::vector<Field>& getFields() const { return fields; }

  private:
    std::string name;
    std::vector<Field> fields;
  }; // end InfoNode class

  // ---------------------------------------------------------------------------
  //  SortNode
  //
  //  Represents `sort <expr> ascend|descend` as a region (or object/
  //  composite) statement.  The expression is typically something like
  //  `pt(jet)` or `mass(Z)`.
  // ---------------------------------------------------------------------------
  class SortNode : public Expr {
  public:
    SortNode(int _uid, Token t, Expr* _expr, std::string _direction) {
      uid = _uid;
      tok = t;
      expr = _expr->clone();
      direction = _direction;
    }

    SortNode(SortNode& sn) {
      uid = sn.uid;
      tok = sn.tok;
      expr = sn.expr->clone();
      direction = sn.direction;
    }

    SortNode(SortNode& sn, int _uid) {
      uid = _uid;
      tok = sn.tok;
      expr = sn.expr->clone();
      direction = sn.direction;
    }

    Expr* clone() { return new SortNode(*this); }
    Expr* clone(int c) {
      Expr* n = new SortNode(*this);
      n->uid = c;
      return n;
    }

    double value() { return std::nan(""); }
    Token getToken() { return tok; }
    std::string getId() { return "SORT"; }
    int getUId() { return uid; }
    Expr* getExpr() { return expr; }
    std::string getDirection() const { return direction; }

  private:
    Expr* expr;
    std::string direction;
  }; // end SortNode class

  // ---------------------------------------------------------------------------
  //  BinsNode
  //
  //  Represents `bins <variable> e0 e1 e2 ...` -- splits a region along
  //  a variable at the listed edges.  We only store the edge values; the
  //  enforcing that bins remain disjoint is the user's responsibility.
  // ---------------------------------------------------------------------------
  class BinsNode : public Expr {
  public:
    BinsNode(int _uid, Token t, Expr* _var, std::vector<double> _edges) {
      uid = _uid;
      tok = t;
      var = _var->clone();
      edges = _edges;
    }

    BinsNode(BinsNode& bn) {
      uid = bn.uid;
      tok = bn.tok;
      var = bn.var->clone();
      edges = bn.edges;
    }

    BinsNode(BinsNode& bn, int _uid) {
      uid = _uid;
      tok = bn.tok;
      var = bn.var->clone();
      edges = bn.edges;
    }

    Expr* clone() { return new BinsNode(*this); }
    Expr* clone(int c) {
      Expr* n = new BinsNode(*this);
      n->uid = c;
      return n;
    }

    double value() { return std::nan(""); }
    Token getToken() { return tok; }
    std::string getId() { return var->getId(); }
    int getUId() { return uid; }
    Expr* getVar() { return var; }
    const std::vector<double>& getEdges() const { return edges; }

  private:
    Expr* var;
    std::vector<double> edges;
  }; // end BinsNode class

  class ITENode : public Expr {
  public:
    ITENode(int _uid, Token t, Expr* cond, Expr* then, Expr* _else) {
      uid = _uid;
      condition = cond;
      thenBranch = then;
      elseBranch = _else;
      tok = t;
    }

    ITENode(ITENode& iten) {
      uid = iten.uid;
      condition = iten.condition;
      thenBranch = iten.thenBranch;
      elseBranch = iten.elseBranch;
      tok = iten.tok;
    }

    Expr* clone() { return new ITENode(*this); }

    Expr* clone(int c) {
      Expr* rn = new ITENode(*this);
      rn->uid = c;
      return rn;
    }

    double value() { return std::nan(""); }
    Token getToken() { return tok; }
    std::string getId() { return "ITE"; }
    int getUId() { return uid; }


    Expr* getCondition() { return condition; }
    Expr* getThenBranch() { return thenBranch; }
    Expr* getElseBranch() { return elseBranch; }

  private:
    Expr* condition;
    Expr* thenBranch;
    Expr* elseBranch;
  };
} // end namespace adl.

#endif
