// AST semantic checks.
#include "semantic_checks.h"
#include <cassert>

namespace adl {

  std::string tolower(std::string s);
  std::string toupper(std::string s);

  FunctionNode* getFunctionNode(Expr* expr) {
    return static_cast<FunctionNode*>(expr);
  }

  VarNode* getVarNode(Expr* expr) {
    return static_cast<VarNode*>(expr);
  }

  NumNode* getNumNode(Expr* expr) {
    return static_cast<NumNode*>(expr);
  }

  DefineNode* getDefineNode(Expr* expr) {
    return static_cast<DefineNode*>(expr);
  }

  BinNode* getBinNode(Expr* expr) {
    return static_cast<BinNode*>(expr);
  }

  astObjectNode* getObjectNode(Expr* expr) {
    return static_cast<astObjectNode*>(expr);
  }

  RegionNode* getRegionNode(Expr* expr) {
    return static_cast<RegionNode*>(expr);
  }

  CommandNode* getCommandNode(Expr* expr) {
    return static_cast<CommandNode*>(expr);
  }

  HistoNode* getHistoNode(Expr* expr) {
    return static_cast<HistoNode*>(expr);
  }

  ITENode* getITENode(Expr* expr) {
    return static_cast<ITENode*>(expr);
  }

  int binOpCheck(Expr* b) {
    assert(b != nullptr && "NULL pointer.");
    if(b->getToken() == "EXPROP" || b->getToken() == "LOGICOP"
        || b->getToken() == "COMPAREOP" || b->getToken() == "FACTOROP") {
      return 0;
    }
    return 1;
  }

  FILE *fp;

  // template for parsing a binnode.

  // if(l) is a binop - do call to binopfunction
  // reconcile the operator.
  // if(r) is a binop - do call to binopfunction
  // then parse remaining binop pieces.

  int printNode(const int uid1, const char* str, const int uid2, const int uid3) {
    fprintf(fp, "%d [label=\"%s\", fontname=\"monospace\", style=filled, fillcolor=mintcream];\n ", uid1, str);
    fprintf(fp, "%d->%d\n", uid2, uid3);

    return 0;
  }

  int printDotOp(Expr* e) {
    VarNode *c = getVarNode(e);
    printNode(c->getUId()+1, (c->getDotOp()).c_str(), c->getUId(), c->getUId()+1);

    return 0;
  }

  int printNum(Expr* n, Expr* b) {
    NumNode* e = getNumNode(b);
    printNode(e->getUId(), (e->getId()).c_str(), n->getUId(), e->getUId());
    return 0;
  }

  int printVar(Expr* n, Expr* b) {
    VarNode *e = getVarNode(b);
    std::cout << "VarNode: " << e->getId() << " ";
    printNode(e->getUId(), (e->getId()).c_str(), n->getUId(), e->getUId());

    std::vector<int> acc = e->getAccessor();
    std::string range = "";
    if(acc.size() > 0) {
      for(int i = 0; i < acc.size(); i++) {
        if(i > 0) range += " : ";
        range += std::to_string(acc[i]);
        std::cout << "ACCESSOR LOOP\n";
      }
      if(e->getDotOp() != "") {
        printDotOp(e);
      }
      printNode(e->getUId()+1, (range).c_str(), e->getUId(), e->getUId()+1);

      std::cout << "RANGE: " << range << "\n";
    }
    std::cout << "fin\n";
    return 0;
  }

  int printFunction(Expr* n, Expr* b) {
    FunctionNode* fn = getFunctionNode(b);
    VarNode *vr = getVarNode(fn->getVar());
    int idr = vr->getUId();
    std::cout << "DEF FUNC: " << vr->getId() << "\n";
    printVar(n,vr);
    // loop through the function's params.
    ExprVector prms = fn->getParams();
    for(auto e: prms) {
      std::cout << "PRMS: " << e->getToken() << ", ";
      if(binOpCheck(e) == 0) {
        std::cout << "BINOP for FUNCTION\n";
        BinNode *bin = getBinNode(e);
        printBinNode(vr, bin);
      }
      else if(e->getToken() == "ID") {
        printVar(vr,e);
      }
    }
    std::cout << std::endl;
    return 0;
  }

  int printBinNode(Expr* n, BinNode* b) {
    Expr* l = b->getLHS();
    Expr* r = b->getRHS();
    VarNode *vl, *vr;
    NumNode *nl, *nr;
    int idr, idl;

    if(l->getToken() == "ID") { // function needs to have leaves of params
      vl = getVarNode(l);
      idl = vl->getUId();
      printVar(b,l);
    }
    if(l->getToken() == "FUNCTION") {
      FunctionNode* fn = getFunctionNode(l);
      vl = getVarNode(fn->getVar());
      idl = vl->getUId();
      printVar(b,vl);
      // loop through the function's params.
      ExprVector prms = fn->getParams();
      for(auto e: prms) {
        printNode(e->getUId(), (e->getId()).c_str(), idl, e->getUId());
      }

    }
    if(l->getToken() == "INT" || l->getToken() == "REAL") {
      nl = getNumNode(l);
      idl = nl->getUId();
      printNode(idl, (nl->getId()).c_str(), b->getUId(), idl);
    }
    if(binOpCheck(l) == 0) {
      printBinNode(static_cast<Expr*>(b),getBinNode(l));
    }

    fprintf(fp, "%d [label=\"%s\", fontname=\"monospace\", style=filled, fillcolor=mintcream];\n ", b->getUId(), (b->getOp()).c_str());

    if(r->getToken() == "ID") {
      vr = getVarNode(r);
      idr = vr->getUId();
      printVar(b,r);
    }
    if(r->getToken() == "FUNCTION") {
      printFunction(b,r);
    }
    if(r->getToken() == "INT" || r->getToken() == "REAL") {
      nr = getNumNode(r);
      idr = nr->getUId();
      printNode(idr, (nr->getId()).c_str(), b->getUId(), idr);
    }
    if(binOpCheck(r) == 0) {
      printBinNode(static_cast<Expr*>(b),getBinNode(r));
    }

    //fprintf(fp, "%d [label=\"%s\", fontname=\"monospace\", style=filled, fillcolor=mintcream];\n ", b->getUId(), (b->getToken()).c_str());

    fprintf(fp, "%d->%d\n", n->getUId(), b->getUId());
//    fprintf(fp, "%d->%d\n", b->getUId(), b->getUId()+1);
    return 0;
  }

  int printITE(Expr* n, Expr* b) {
    if(b->getToken() == "ITE") {
      ITENode* ite = getITENode(b);
      Expr* i = ite->getCondition();
      Expr* t = ite->getThenBranch();
      Expr* e = ite->getElseBranch();

      if(binOpCheck(i) == 0) {
        printBinNode(n, getBinNode(i));
      }
      if(binOpCheck(t) == 0) {
        printBinNode(n, getBinNode(t));
      }
      if(binOpCheck(e) == 0) {
        printBinNode(n, getBinNode(e));
      }
    }

    return 0;
  }

  int printDefines(Expr* n) {
    VarNode* var = getVarNode(getDefineNode(n)->getVar());
    printVar(n,var);

    Expr* b = getDefineNode(n)->getBody();

    if(binOpCheck(b) == 0) {
      BinNode* bin = getBinNode(getDefineNode(n)->getBody());
      printBinNode(n, bin);
    }
    else if(b->getToken() == "FUNCTION") {
      printFunction(n,b);
    }
    else if(b->getToken() == "ID") {
      printVar(n,b);
    }
    else if(b->getToken() == "INT" || b->getToken() == "REAL") {
      printNum(n,b);
    }

    return 0;
  }

  int printRegions(Expr* n) {
    RegionNode *rn = static_cast<RegionNode*>(n);
    printNode(rn->getVarUId(), (rn->getId()).c_str(), rn->getUId(), rn->getVarUId());

    ExprVector ev = rn->getStatements();
    int stid = rn->getUId()+1; // For STATEMENTS node.
    Expr* stnode = new RegionNode(stid, "STATEMENTS", rn->getVar(), ExprVector());
    printNode(stid, (stnode->getToken()).c_str(), rn->getUId(), stnode->getUId());

    for(auto& stmnt: ev) {
      // Non-CommandNode statement types in a region (introduced by the
      // syntax extension: sort / bins) are rendered without reading a
      // condition off the CommandNode.
      if(stmnt->getToken() == "SORT") {
        SortNode* sn = static_cast<SortNode*>(stmnt);
        std::string lbl = "SORT(" + sn->getDirection() + ")";
        printNode(stmnt->getUId(), lbl.c_str(), stnode->getUId(), stmnt->getUId());
        continue;
      }
      if(stmnt->getToken() == "BINS") {
        BinsNode* bn = static_cast<BinsNode*>(stmnt);
        std::string lbl = "BINS(" + bn->getId() + ")";
        printNode(stmnt->getUId(), lbl.c_str(), stnode->getUId(), stmnt->getUId());
        continue;
      }
      Expr* cond = static_cast<CommandNode*>(stmnt)->getCondition();
      printNode(stmnt->getUId(), (stmnt->getToken()).c_str(), stnode->getUId(), stmnt->getUId());
      if(binOpCheck(cond) == 0) {
        BinNode* bin = getBinNode(cond);
        printBinNode(stmnt, bin);
      }
      else if(cond->getToken() == "FUNCTION") {
        printFunction(stmnt, cond);
      }
      else if(cond->getToken() == "ID") {
        printVar(stmnt,cond);
      }
      else if(cond->getToken() == "ITE") {
        std::cout << "NEED TO PRINT ITE NODE\n";
        printITE(stmnt, cond);
      }
    }

    return 0;
  }

  int printObjects(Expr* n) {
    astObjectNode *on = static_cast<astObjectNode*>(n);
    printNode(on->getVarUId(), (on->getId()).c_str(), on->getUId(), on->getVarUId());

    ExprVector ev = on->getStatements();
    int stid = on->getUId()+1; // For STATEMENTS node.
    Expr* stnode = new astObjectNode(stid, "STATEMENTS", on->getVar(), ExprVector());
    printNode(stid, (stnode->getToken()).c_str(), on->getUId(), stnode->getUId());

    for(auto& stmnt: ev) {
      Expr* cond = static_cast<CommandNode*>(stmnt)->getCondition();
      printNode(stmnt->getUId(), (stmnt->getToken()).c_str(), stnode->getUId(), stmnt->getUId());
      if(binOpCheck(cond) == 0) {
        BinNode* bin = getBinNode(cond);
        printBinNode(stmnt, bin);
      }
      else if(cond->getToken() == "FUNCTION") {
        printFunction(stmnt, cond);
      }
      else if(cond->getToken() == "ID") {
        printVar(stmnt,cond);
      }
    }

    return 0;
  }

  // ---------------------------------------------------------------------------
  //  Pretty printers for the newly-introduced AST nodes.  These mirror the
  //  style of printObjects / printRegions but surface the extra metadata
  //  that the new nodes carry -- combinator + bindings for composites,
  //  direction for sort, edge list for bins, key/value for info.
  // ---------------------------------------------------------------------------
  int printComposite(Expr* n) {
    CompositeNode* cn = static_cast<CompositeNode*>(n);
    printNode(cn->getVarUId(), (cn->getId()).c_str(), cn->getUId(), cn->getVarUId());

    // Render the combinator + bindings as a single sub-label so that
    // dot's layout engine keeps them attached to the composite.
    std::string combLabel = cn->getCombinator();
    if(combLabel.empty()) combLabel = "(legacy take)";
    combLabel += "(";
    bool first = true;
    for(const auto& b: cn->getBindings()) {
      if(!first) combLabel += ", ";
      combLabel += b.collection;
      if(!b.alias.empty()) combLabel += " " + b.alias;
      first = false;
    }
    combLabel += ")";
    int combUid = cn->getUId() + 1;
    printNode(combUid, combLabel.c_str(), cn->getUId(), combUid);

    ExprVector ev = cn->getStatements();
    int stid = cn->getUId() + 2; // STATEMENTS node (+2 to stay clear of combUid)
    fprintf(fp, "%d [label=\"STATEMENTS\", fontname=\"monospace\", style=filled, fillcolor=mintcream];\n ", stid);
    fprintf(fp, "%d->%d\n", cn->getUId(), stid);

    for(auto& stmnt: ev) {
      Expr* cond = nullptr;
      if(stmnt->getToken() == "SORT") {
        SortNode* sn = static_cast<SortNode*>(stmnt);
        std::string lbl = "SORT(" + sn->getDirection() + ")";
        printNode(stmnt->getUId(), lbl.c_str(), stid, stmnt->getUId());
        continue;
      }
      if(stmnt->getToken() == "BINS") {
        BinsNode* bn = static_cast<BinsNode*>(stmnt);
        std::string lbl = "BINS(" + bn->getId() + ")";
        printNode(stmnt->getUId(), lbl.c_str(), stid, stmnt->getUId());
        continue;
      }
      if(stmnt->getToken() == "DEFINE") {
        printNode(stmnt->getUId(), "DERIVED", stid, stmnt->getUId());
        printDefines(stmnt);
        continue;
      }
      cond = static_cast<CommandNode*>(stmnt)->getCondition();
      printNode(stmnt->getUId(), (stmnt->getToken()).c_str(), stid, stmnt->getUId());
      if(binOpCheck(cond) == 0) {
        BinNode* bin = getBinNode(cond);
        printBinNode(stmnt, bin);
      }
      else if(cond && cond->getToken() == "FUNCTION") {
        printFunction(stmnt, cond);
      }
      else if(cond && cond->getToken() == "ID") {
        printVar(stmnt, cond);
      }
    }
    return 0;
  }

  int printInfo(Expr* n) {
    InfoNode* in = static_cast<InfoNode*>(n);
    std::string name = in->getId();
    if(name.empty()) name = "<anonymous>";
    printNode(in->getUId() + 1, name.c_str(), in->getUId(), in->getUId() + 1);
    int i = 2;
    for(const auto& f: in->getFields()) {
      std::string lbl = f.key + ": " + f.value;
      printNode(in->getUId() + i, lbl.c_str(), in->getUId(), in->getUId() + i);
      ++i;
    }
    return 0;
  }

  int printSort(Expr* n) {
    SortNode* sn = static_cast<SortNode*>(n);
    std::string lbl = "SORT(" + sn->getDirection() + ")";
    printNode(sn->getUId() + 1, lbl.c_str(), sn->getUId(), sn->getUId() + 1);
    return 0;
  }

  int printBins(Expr* n) {
    BinsNode* bn = static_cast<BinsNode*>(n);
    std::string lbl = "BINS(" + bn->getId() + ")";
    printNode(bn->getUId() + 1, lbl.c_str(), bn->getUId(), bn->getUId() + 1);
    return 0;
  }

  int print(ExprVector& _ast) {
    int i = 0;
    for(auto& n: _ast) {
      i++;

      fprintf(fp, "ordering = \"out\"");
      fprintf(fp, "%d [label=\"%s\", fontname=\"monospace\", style=filled, fillcolor=mintcream];\n ", n->getUId(), (n->getToken()).c_str());

      if(n->getToken() == "DEFINE") {
        printDefines(n);
      }
      if(n->getToken() == "REGION") {
        printRegions(n);
      }
      if(n->getToken() == "OBJECT") {
        printObjects(n);
      }
      if(n->getToken() == "COMPOSITE") {
        printComposite(n);
      }
      if(n->getToken() == "INFO") {
        printInfo(n);
      }
      if(n->getToken() == "SORT") {
        printSort(n);
      }
      if(n->getToken() == "BINS") {
        printBins(n);
      }
    }
    return 0;
  }

  int printAST(ExprVector& _ast) {
    std::cout << "\n==== PRINT AST ====\n";
    fp = fopen("ast.dot", "w");
    fprintf(fp, "digraph print {\n ");
    print(_ast);
    fprintf(fp, "}\n ");
    fclose(fp);
    std::cout << "\n====           ====\n";

    return 0;
  }

  std::string typeCheck(Expr* node, Driver& drv) {
    std::string type = "UNKNOWN";
    if(binOpCheck(node) == 0) {
      typeCheck(getBinNode(node)->getLHS(),drv);
      typeCheck(getBinNode(node)->getRHS(),drv);
    }

    std::cout << "typecheck token: " << node->getToken() << "\n";
    if(node->getToken() == "INT") { std::cout << " : INTEGER\n"; return node->getToken(); }
    if(node->getToken() == "REAL") { std::cout << " : DOUBLE\n"; return node->getToken(); }
    if(node->getToken() == "ID") {
      std::cout << "VAR := " << node->getId() << " \n";
      VarNode* vn = getVarNode(node);
      if(vn->getType() == "") {
        std::cout << "vn type empty\n";
        vn->setType(drv.findDep(vn->getId()));
        std::cout << "Type set: " << vn->getType() << "\n";
        type = vn->getType();
      }
      else {
        std::cout << "Type Found: " << vn->getType() << "\n";
        type = vn->getType();
      }
    }
    if(node->getToken() == "FUNCTION") {
      // Here the function input and output should be checked.
      std::cout << "FUNCTION NODE\n";
    }
    return type;
  }

  int typeCheck(Driver& drv) {
    std::string type;
    for(auto& v: drv.ast) {
      std::string token = v->getToken();
      std::cout << "TypeCheck token: " << token << "\n";
      if(token == "DEFINE") {
        std::cout << "\n====define====\n";
        DefineNode* define = getDefineNode(v);
        Expr* body = define->getBody();
        if(binOpCheck(body) == 0) {
          BinNode* bin = getBinNode(body);
          type = typeCheck(bin->getLHS(),drv);
          type = typeCheck(bin->getRHS(),drv);
          drv.dependencyChart[toupper(type)].push_back(define->getId());
        }
        if(body->getToken() == "FUNCTION") {
          type = typeCheck(body,drv);
        }

      }
      if(token == "REGION") {
        std::cout << "\n====region====\n";
        RegionNode* region = static_cast<RegionNode*>(v);
        std::vector<Expr*> vv = region->getStatements();
        for(auto& s: vv) {
          // Skip non-CommandNode statements introduced by the extension.
          if(s->getToken() == "SORT" || s->getToken() == "BINS") continue;
          Expr* cond = static_cast<CommandNode*>(s)->getCondition();
          if(binOpCheck(cond) == 0) {
            BinNode* bin = getBinNode(cond);
            typeCheck(bin->getLHS(),drv);
            typeCheck(bin->getRHS(),drv);
          }
          if(cond->getToken() == "FUNCTION") {
            typeCheck(cond,drv);

          }
        }
      }
      if(token == "OBJECT") {
        std::cout << "\n====object====\n";
        astObjectNode* object = static_cast<astObjectNode*>(v);
        std::vector<Expr*> vv = object->getStatements();
        for(auto& s: vv) {
          if(s->getToken() == "SORT" || s->getToken() == "BINS") continue;
          Expr* cond = static_cast<CommandNode*>(s)->getCondition();
          if(binOpCheck(cond) == 0) {
            BinNode* bin = getBinNode(cond);
            typeCheck(bin->getRHS(),drv);
            typeCheck(bin->getRHS(),drv);
          }
          if(cond->getToken() == "FUNCTION") {
            typeCheck(cond,drv);

          }
        }
      }
      if(token == "COMPOSITE") {
        std::cout << "\n====composite====\n";
        CompositeNode* composite = static_cast<CompositeNode*>(v);
        for(auto& s: composite->getStatements()) {
          if(s->getToken() == "SORT" || s->getToken() == "BINS") continue;
          if(s->getToken() == "DEFINE") {
            Expr* bdy = getDefineNode(s)->getBody();
            if(binOpCheck(bdy) == 0) {
              BinNode* bin = getBinNode(bdy);
              typeCheck(bin->getLHS(),drv);
              typeCheck(bin->getRHS(),drv);
            }
            continue;
          }
          Expr* cond = static_cast<CommandNode*>(s)->getCondition();
          if(binOpCheck(cond) == 0) {
            BinNode* bin = getBinNode(cond);
            typeCheck(bin->getLHS(),drv);
            typeCheck(bin->getRHS(),drv);
          }
          if(cond->getToken() == "FUNCTION") {
            typeCheck(cond,drv);
          }
        }
      }
    }
    std::cout << "\n==== dependency chart ====\n\n";
    for(auto &d : drv.dependencyChart) {
      std::cout << d.first << "\n  ";

      for(auto &v : d.second) {
        std::cout << v << ", ";
      }
      std::cout << "\n";
    }
    std::cout << "\n";
    return 0;
  }

  void printError(std::string var) {
    std::cout << "ERROR: VAR " << var << " IS NOT DECLARED\n";
  }

  int checkTables(Driver& drv, Expr* v) {
    std::string var = v->getId();
    if(drv.checkObjectTable(var) == 0) return 0;
    // for(auto e: drv.objectTable) {
    //   if(var == e) return 0;
    // }
    if(drv.checkDefinitionTable(var) == 0) return 0;
    // for(auto e: drv.definitionTable) {
    //   if(var == e) return 0;
    // }
    if(drv.checkRegionTable(var) == 0) return 0;
    // for(auto e: drv.regionTable) {
    //   if(var == e) return 0;
    // }
    printError(var);
    return 1;
  }

  int parseBinNode(Driver& drv, BinNode* b) {
    Expr* lhs = b->getLHS();
    Expr* rhs = b->getRHS();
    std::cout << "binOp: " << b->getOp() << "\n";
    int res = 0;
    int fres = 0;

    std::cout << "LHS TOKEN: " << lhs->getToken() << "\n";
    std::cout << "RHS TOKEN: " << rhs->getToken() << "\n";

    if(binOpCheck(lhs) == 0) {
      res = parseBinNode(drv, getBinNode(lhs));
    }
    if(res == 1) fres = 1;
    if(binOpCheck(rhs) == 0) {
      res = parseBinNode(drv, getBinNode(rhs));
    }
    if(res == 1) fres = 1;

    if(lhs->getToken() == "ID") {
      res = checkTables(drv, lhs);
    }
    if(res == 1) fres = 1;

    if(rhs->getToken() == "ID") {
      res = checkTables(drv, rhs);
    }
    if(res == 1) fres = 1;

    return fres;
  }

  // "Declare before use check"
  int checkDecl(Driver& drv) {
    // Check that the objects and defines in regions have been declared first.
    // Doesn't check function parameters yet...
    int res = 0;
    for(auto v: drv.ast) {
      std::cout << "RES: " << res << "\n";
      if(res == 1) { return res; }
      std::string token = v->getToken();
      if(token == "OBJECT") {
        std::cout << "\n==== object sem checks ====\n";
        astObjectNode* object = static_cast<astObjectNode*>(v);
        std::vector<Expr*> stmnts = object->getStatements();
        for(auto s: stmnts) {
          Expr* cond = static_cast<CommandNode*>(s)->getCondition();
          token = s->getToken();
          if(token == "TAKE") {
            // Check the takes for DBU.
            std::string var = cond->getId();
            std::cout << "var: " << var << "\n";
            if(tolower(var) == "union") {
              std::cout << "UNION function\n";
            }
            else if(drv.check_object_table(var) == 1 && drv.checkObjectTable(var) == 1) {
              printError(var);
              res = 1;
            }
          }
        }
      }
      if(token == "REGION") {
        std::cout << "\n==== region sem checks ====\n";
        RegionNode* region = static_cast<RegionNode*>(v);
        std::cout  << " uid: " << region->getUId() << "\n";
        std::cout << "region->getToken(): " << region->getToken() << "\n";
        std::cout << "region->getId(): " << region->getId() << "\n";
        std::vector<Expr*> stmnts = region->getStatements();
        for(auto& s: stmnts) {
          std::cout << "s->getId(): " << s->getId() << "\n";
          std::cout << "s->getToken(): " << s->getToken() << "\n";
//          if(s->getToken() == "histo") continue;
          // Skip the non-CommandNode statement types introduced with the
          // syntax extension; they carry their own payload types and
          // must not be cast to CommandNode.
          if(s->getToken() == "SORT" || s->getToken() == "BINS") continue;
          Expr* cond = static_cast<CommandNode*>(s)->getCondition();
          std::cout << "cond->getId(): " << cond->getId() << "\n";
          if(s->getId() == "" || toupper(s->getToken()) == "HISTO" || checkTables(drv,cond) == 0) { std::cout << "continuing\n"; continue; }
          if(binOpCheck(cond) == 0) {
            BinNode* bin = getBinNode(cond);
            res = parseBinNode(drv, bin);
          }
          if(cond->getToken() == "ID") {
            res = checkTables(drv, cond);
          }
        }
      }
      if(token == "COMPOSITE") {
        std::cout << "\n==== composite sem checks ====\n";
        CompositeNode* cn = static_cast<CompositeNode*>(v);
        // The bindings' `collection` names should resolve to known
        // objects (or be the special parent particles).
        for(const auto& b: cn->getBindings()) {
          if(drv.check_object_table(b.collection) == 1
              && drv.checkObjectTable(b.collection) == 1) {
            printError(b.collection);
            res = 1;
          }
        }
        // Walk the body with the same leniency as region statements.
        for(auto& s: cn->getStatements()) {
          std::string st = s->getToken();
          if(st == "SORT" || st == "BINS") continue;
          if(st == "DEFINE") {
            // Derived candidate / local define -- body references should
            // resolve against bindings already registered in setTables.
            Expr* bdy = getDefineNode(s)->getBody();
            if(binOpCheck(bdy) == 0) {
              res = parseBinNode(drv, getBinNode(bdy));
            }
            continue;
          }
          Expr* cond = static_cast<CommandNode*>(s)->getCondition();
          if(s->getId() == "" || toupper(st) == "HISTO" || checkTables(drv,cond) == 0) continue;
          if(binOpCheck(cond) == 0) {
            res = parseBinNode(drv, getBinNode(cond));
          }
          if(cond->getToken() == "ID") {
            res = checkTables(drv, cond);
          }
        }
      }
      if(token == "DEFINE") {
        std::cout << "\n==== define sem checks ====\n";
        DefineNode* dn = getDefineNode(v);
        std::cout  << " uid: " << dn->getUId() << "\n";
        std::cout << "define->getToken(): " << dn->getToken() << "\n";
        std::cout << "define->getId(): " << dn->getId() << "\n";
        Expr* bdy = dn->getBody();

        if(binOpCheck(bdy) == 0) {
          BinNode* bin = getBinNode(bdy);
          res = parseBinNode(drv, bin);
        }
        if(bdy->getToken() == "ID") {
          res = checkTables(drv,bdy);
        }
        if(bdy->getToken() == "FUNCTION") {
          std::cout << "Function def\n";
        }
      }
    }
    std::cout << "\n";

    drv.setDependencyChart();
    return res;
  }

  void collectBinOpers(Expr* body, ExprVector& operands) {
    BinNode* bin = getBinNode(body);
    Expr* rhs = bin->getRHS();
    Expr* lhs = bin->getLHS();

    if(binOpCheck(rhs) == 0) collectBinOpers(rhs, operands);
    if(binOpCheck(lhs) == 0) collectBinOpers(lhs, operands);

    if(rhs->getToken() == "ID") operands.push_back(rhs);
    if(lhs->getToken() == "ID") operands.push_back(lhs);

    if(rhs->getToken() == "FUNCTION") {
      FunctionNode* fn = getFunctionNode(rhs);
      operands.push_back(fn->getVar());
    }
    if(lhs->getToken() == "FUNCTION") {
      FunctionNode* fn = getFunctionNode(lhs);
      operands.push_back(fn->getVar());
    }
  }

  void collectBinOpObjects(std::vector<std::string> &objs, BinNode* cond) {
    Expr* lhs = cond->getLHS();
    Expr* rhs = cond->getRHS();

    if(lhs->getToken() == "ID") {
      objs.push_back(lhs->getId());
    }
    else if(lhs->getToken() == "FUNCTION") {
      FunctionNode* func = static_cast<FunctionNode*>(lhs);
      auto params = func->getParams();
      for(auto &p: params) {
        if(p->getToken() == "ID") {
          objs.push_back(p->getId());
        }
      }
    }
    else if(lhs->getToken() == "INT" || lhs->getToken() == "REAL") { /* skip */ }
    else if(binOpCheck(lhs) == 0) {
      BinNode* lhsBin = static_cast<BinNode*>(lhs);
      collectBinOpObjects(objs, lhsBin);
    }

    if(rhs->getToken() == "ID") {
      objs.push_back(rhs->getId());
    }
    else if(rhs->getToken() == "FUNCTION") {
      FunctionNode* func = static_cast<FunctionNode*>(rhs);
      auto params = func->getParams();
      for(auto &p: params) {
        if(p->getToken() == "ID") {
          objs.push_back(p->getId());
        }
      }
    }
    else if(rhs->getToken() == "INT" || rhs->getToken() == "REAL") { /* skip */ }
    else if(binOpCheck(rhs) == 0) {
      BinNode* rhsBin = static_cast<BinNode*>(rhs);
      collectBinOpObjects(objs, rhsBin);
    }
  }

  int printFlowChart(Driver& drv) {
    std::cout << "\n==== PRINT FLOW CHART ====\n";
    fp = fopen("fc.dot", "w");
    fprintf(fp, "digraph print {\n");
    fprintf(fp, "ordering = \"out\"");
    // fprintf(fp, "ordering = \"out\"");
    // fprintf(fp, "overlap = prism");
    // fprintf(fp, "overlap_scaling = 0.01");
    // fprintf(fp, "ratio = 1.618");

    ExprVector _ast = drv.ast;
    std::set<std::string> prints;
    for(auto& n: _ast) {

      if(n->getToken() == "DEFINE") {
        DefineNode* dn = getDefineNode(n);

      }
      if(n->getToken() == "REGION") {
        RegionNode* rn = getRegionNode(n);
        auto stmnts = rn->getStatements();

        std::string regName = rn->getId();
        prints.insert(regName + "[shape= box, color=green]\n");

        for(auto&s: stmnts) {
          // Region inheritance: a `take <other-region>` at the head of a
          // region pulls in the parent region's criteria.  Represent it
          // in the flow chart as a dashed green edge from parent to child.
          if(s->getToken() == "TAKE") {
            Expr* tcond = static_cast<CommandNode*>(s)->getCondition();
            std::string parent = tcond->getId();
            prints.insert("  " + parent + " -> " + regName
                          + " [color=\"darkgreen\", style=\"dashed\", label=\"inherits\"]\n");
            continue;
          }
          // `sort` / `bins` inside a region don't draw data-flow edges
          // on their own -- they're visualised via the AST graph.
          if(s->getToken() == "SORT" || s->getToken() == "BINS") {
            continue;
          }
          Expr* cond = static_cast<CommandNode*>(s)->getCondition();
          std::string var = cond->getId();

          std::vector<std::string> objs;
          if(binOpCheck(cond) == 0) {
            collectBinOpObjects(objs, static_cast<BinNode*>(cond));
            for(auto& o: objs) {
              if(drv.checkDefinitionTable(o) != 0 && drv.checkObjectTable(o) == 0) {
                if(toupper(o) != "METLV") // This is dirty. It can't stay...
                  prints.insert("  " + o + " -> " + rn->getId() + " [color=\"grey\"]\n");
              }
            }
          }
          else if(cond->getToken() == "FUNCTION") {
            FunctionNode* func = static_cast<FunctionNode*>(cond);
            auto params = func->getParams();
            for(auto &p: params) {
              if(p->getToken() == "ID") {
                if(drv.checkObjectTable(cond->getId()) == 0 || drv.checkRegionTable(cond->getId()) == 0)
                  prints.insert("  " + p->getId() + " -> " + regName + " [color=\"grey\"]\n");
              }
            }
          }
          else if(cond->getToken() == "ID") {
            if(drv.checkObjectTable(cond->getId()) == 0 || drv.checkRegionTable(cond->getId()) == 0)
              prints.insert("  " + cond->getId() + " -> " + regName + "[color=\"green\"]");
          }
        }
      }
      if(n->getToken() == "OBJECT") {
        astObjectNode* on = getObjectNode(n);
        auto stmnts = on->getStatements();

        for(auto &s: stmnts) {
          if(s->getToken() == "TAKE") {
            Expr* cond = static_cast<CommandNode*>(s)->getCondition();
            std::string var = cond->getId();
            std::string varDeclType = drv.getObjectDeclType(var);
            if(varDeclType != "NOT FOUND" && varDeclType == "PARENT") {
              prints.insert(var + " [color=\"red\"]\n");
              prints.insert(on->getId() + " [color=\"blue\"]\n");
              prints.insert("  " + var + " -> " + on->getId() + " [color=\"blue\"]\n");
            }
            else if(drv.checkObjectTable(var) == 0) { // Here means its a declared type.
              prints.insert(on->getId() + " [color=\"blue\"]\n");
              prints.insert("  " + var + " -> " + on->getId() + " [color=\"blue\"]\n");
            }
            else {
              std::cout << "Not an object\n";
            }
          }
        }
      }
      // -------------------------------------------------------------------
      // COMPOSITE: style the node distinctly (purple) and draw one edge
      // per binding collection, labelled with the binding's alias when
      // available.  This makes it clear at a glance that a composite is
      // built from one or more underlying collections.
      // -------------------------------------------------------------------
      if(n->getToken() == "COMPOSITE") {
        CompositeNode* cn = static_cast<CompositeNode*>(n);
        std::string comb = cn->getCombinator();
        std::string label = cn->getId();
        if(!comb.empty()) label += "\\n[" + comb + "]";
        prints.insert(cn->getId() + " [shape=hexagon, color=\"purple\", label=\""
                      + label + "\"]\n");
        for(const auto& b: cn->getBindings()) {
          std::string edgeLabel = b.alias.empty() ? b.collection : b.alias;
          prints.insert("  " + b.collection + " -> " + cn->getId()
                        + " [color=\"purple\", label=\"" + edgeLabel + "\"]\n");
        }
      }
    }

    for(auto& p: prints) {
      fprintf(fp, "%s", p.c_str());
    }

    fprintf(fp, "}\n ");
    fclose(fp);
    std::cout << "\n====                 ====\n";

    return 0;
  }
} // end namespace adl
