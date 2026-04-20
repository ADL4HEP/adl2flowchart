%skeleton "lalr1.cc"
%require "3.7.4"
%defines "Parser.h"
%output "Parser.cpp"
%define api.parser.class { Parser }

%define api.token.constructor
%define api.value.type variant
%define parse.assert
%define api.namespace { adl }

%code requires
{
  #include <iostream>
  #include <string>

  namespace adl {
      class Scanner;
      class Driver;
      class Expr;
  }
}

%code top
{
  #include <iostream>
  #include "scanner.hpp"
  #include "Parser.h"
  #include "driver.h"

namespace adl {
  typedef std::vector<Expr*> ExprVector;
  ExprVector lists;
  ExprVector paramlist;
  ExprVector histoParamList;
  ExprVector histoBinsLists;

  std::vector<int> intLists;
  std::vector<double> doubleLists;

  // State for composite-block parsing.  A composite's `take` introduces
  // named bindings via a combinator; we collect them here while the body
  // is being recognised, then hand them off when the block rule fires.
  std::vector<CompositeNode::Binding> compositeBindings;
  std::string compositeCombinator;

  // Edges for `bins <var> e0 e1 e2 ...`.
  std::vector<double> binsEdges;

  // Collection IDs for `take union(a, b, c, ...)` with arbitrary arity.
  // Collected left-to-right while `union_id_list` reduces; drained when
  // the surrounding `take` rule fires.
  std::vector<Expr*> unionArgs;

  int cutcount;
  int counter = 0;
  int incrementCounter() { counter += 2; return counter; }
}

  static adl::Parser::symbol_type yylex(adl::Scanner &scanner, adl::Driver &driver) {
         return scanner.adl_yylex();
  }
  // extern FILE* adl::Scanner::yyin;
}

%lex-param { adl::Scanner &scanner }
%lex-param { adl::Driver &driver }
%parse-param { adl::Scanner &scanner }
%parse-param { adl::Driver &driver }
%locations
%define parse.error verbose

%define api.token.prefix {TOK_}

%start start

%token <std::string> DEFINE  REGION  OBJECT  COMPOSITE  TAKE  COMMAND  HISTO  HISTOLIST BIN BINS QUO
%token <std::string> TABLE TABLETYPE  NVARS  ERRORS  UNION  DISJOINT  CARTESIAN  WEIGHT  TRIGGER
%token <std::string> SORT  ASCEND  DESCEND  THIS
%token <std::string> ID  ERROR  FLAG  LPAR  RPAR  VAR  QUOTE  DESC  INFO
%token <std::string> PLUS  SUBTRACT  MULTIPLY  DIVIDE  POW  ASSIGN  PLUSMINUS
%token <std::string> GT  LT  GE  LE  EQ NE  TRUE  FALSE
%token <std::string> AND  OR  NOT  PIPE  LBRACKET  RBRACKET  LCBRACE  RCBRACE  COLON
%token <std::string> QUES  COMMA  DOT  INCLUSIVE  EXCLUSIVE  UNDERSCORE
%token <int> INT
%token <double> REAL

%nterm <adl::Expr*> function param_list criterion definition region_block object_block
%nterm <adl::Expr*> composite_block composite_stmt
%nterm <adl::Expr*> info_block region_take
%nterm <adl::Expr*> id term factor id_qualifier id_qualifiers dot_op not decl_name
%nterm <adl::Expr*> take_id take real int condition expr range chain chained_cond
%nterm <adl::Expr*> table num id_list id_list_params union_id_list
%nterm <std::string> compare_op logic_op expr_op factor_op combinator
%nterm <std::string> binding binding_list bin_edges region_takes
%nterm <std::vector<double>> bins
%nterm <double> tablelist value
%nterm <bool> boolean
%nterm <int> index

%%
// A file is a sequence of top-level items.  Top-level items include:
//   * info blocks (metadata, zero or more, anywhere)
//   * object blocks
//   * composite blocks
//   * region blocks / histoList blocks
//   * global define statements
//   * table blocks
//
// This rule intentionally keeps the grammar permissive: the old grammar
// fixed the order ("info objects" or "info table objects"), which made
// it impossible to put multiple `info` blocks (e.g. `info analysis`
// followed by `info adl`) in a single file.  See adl_syntax_summary.md.
start : top_stmts                               {}
      ;

top_stmts : top_stmt                            {}
          | top_stmt top_stmts                  {}
          ;

top_stmt : info_block                           {}
         | object_block                         {}
         | composite_block                      {}
         | region_block                         {}
         | definition                           {}
         ;

// `info <name> <field_tokens>` -- fields are stored opaquely for now so
// that arbitrary value text does not fight the rest of the grammar.
// A future pass can split the tokens into structured (key, value) pairs.
info_block : INFO id info_tokens_opt
             { $$ = new InfoNode(incrementCounter(), "INFO",
                                 $2->getId(),
                                 std::vector<InfoNode::Field>{});
               driver.ast.push_back($$);
               std::cout << "info: " << $2->getId() << "\n"; }
           | INFO info_tokens_opt
             { // anonymous info block (name omitted)
               $$ = new InfoNode(incrementCounter(), "INFO", "",
                                 std::vector<InfoNode::Field>{});
               driver.ast.push_back($$);
               std::cout << "info: <anonymous>\n"; }
           ;

info_tokens_opt : /* empty */                   {}
                | info_tokens                   {}
                ;

info_tokens : info_token info_tokens            {}
            | info_token                        {}
            ;

// Info blocks are metadata only, so be permissive with value tokens.
// This lets unquoted URLs (`hepdata https://example/...`), dotted version
// strings (`arXiv 2501.12345`), hyphenated IDs with `+` glue
// (`id NPS-25-009+NPS-25-010`), etc. flow through without fighting the
// rest of the grammar.  The tokens stream is discarded structurally --
// a future pass can reconstruct (key,value) pairs from raw text.
info_token : ID                                 {}
           | DESC                               {}
           | REAL                               {}
           | INT                                {}
           | DOT                                {}
           | COLON                              {}
           | DIVIDE                             {}
           | PLUS                               {}
           | SUBTRACT                           {}
           /* Common English words that happen to be grammar keywords.
            * Unquoted `title ...` / `hepdata ...` / etc. frequently
            * contain these, e.g. 'b jets and tau leptons'. */
           | AND                                {}
           | OR                                 {}
           | NOT                                {}
           | TRUE                               {}
           | FALSE                              {}
           /* Occasional operator/punctuation leakage in titles and URLs. */
           | MULTIPLY                           {}
           | POW                                {}
           | ASSIGN                             {}
           | GT                                 {}
           | LT                                 {}
           | GE                                 {}
           | LE                                 {}
           | EQ                                 {}
           | NE                                 {}
           | QUES                               {}
           | PIPE                               {}
           | UNDERSCORE                         {}
           | COMMA                              {}
           /* Parens in titles like 'H(125)', process names like 'p p -> t (W)'.
            * Safe here: info_tokens is a flat sequence; no other rule starts
            * with LPAR in info_block's follow-set (top-level starters only). */
           | LPAR                               {}
           | RPAR                               {}
           ;

definition : DEFINE id ASSIGN condition         { $$ = new adl::DefineNode(incrementCounter(), "DEFINE", $2, $4); driver.ast.push_back($$); std::cout << "define: " << $2->getId() << "\n"; }
           | DEFINE id COLON condition          { $$ = new adl::DefineNode(incrementCounter(), "DEFINE", $2, $4); driver.ast.push_back($$); std::cout << "define: " << $2->getId() << "\n"; }
           | table                              { /* make tableNode here. */ }
           /* | DEFINE id ASSIGN id_qualifier id_qualifier         { $$ = new adl::DefineNode(incrementCounter(), "DEFINE", $2, new adl::BinNode(incrementCounter(), "FACTOROP",$4,"+",$5)); driver.ast.push_back($$); std::cout << "define1: " << $2->getId() << "\n"; }
           | DEFINE id COLON id_qualifier id_qualifier          { $$ = new adl::DefineNode(incrementCounter(), "DEFINE", $2, new adl::BinNode(incrementCounter(), "FACTOROP",$4,"+",$5)); driver.ast.push_back($$); std::cout << "define1: " << $2->getId() << "\n"; } */
           ;

table : TABLE ID TABLETYPE ID NVARS
        INT ERRORS boolean tablelist            { /* Put this info into a tableNode. */ }

tablelist : value tablelist                     { doubleLists.push_back($1); }
          | value                               { doubleLists.push_back($1); }
          ;

value : REAL                                    { $$ = $1; }
      ;

function : id LPAR param_list RPAR              { $$ = new adl::FunctionNode(incrementCounter(), "FUNCTION", $1, paramlist); paramlist.clear(); }
         | LCBRACE param_list RCBRACE id        { $$ = new adl::FunctionNode(incrementCounter(), "FUNCTION", $4, paramlist); paramlist.clear(); }
         | PIPE int PIPE                        { Expr* e = new adl::VarNode(incrementCounter(),"ID","abs", "", "", {},""); $$ = new adl::FunctionNode(incrementCounter(), "FUNCTION", e, ExprVector(1,$2)); }
         | PIPE real PIPE                       { Expr* e = new adl::VarNode(incrementCounter(),"ID","abs", "", "", {},""); $$ = new adl::FunctionNode(incrementCounter(), "FUNCTION", e, ExprVector(1,$2)); }
         | PIPE id PIPE                         { Expr* e = new adl::VarNode(incrementCounter(),"ID","abs", "", "", {},""); $$ = new adl::FunctionNode(incrementCounter(), "FUNCTION", e, ExprVector(1,$2)); }
         ;

param_list : chain COMMA param_list             { paramlist.push_back($1); }
           | chain                              { paramlist.push_back($1); }
           ;

object_block : OBJECT decl_name takes                  { $$ = new astObjectNode(incrementCounter(), "OBJECT", $2, lists); driver.ast.push_back($$); lists.clear(); std::cout << "object: " << $2->getId() << "\n"; }
             | OBJECT decl_name takes criteria         { $$ = new astObjectNode(incrementCounter(), "OBJECT", $2, lists); driver.ast.push_back($$); lists.clear(); std::cout << "object: " << $2->getId() << "\n"; }
             | TRIGGER decl_name criteria              { $$ = new astObjectNode(incrementCounter(), "OBJECT", $2, lists); driver.ast.push_back($$); lists.clear(); std::cout << "object: " << $2->getId() << "\n"; }
                          ;

takes: take takes                               { lists.push_back($1); }
     | take                                     { lists.push_back($1); }
     ;

// The TAKE-combinator variadic form is reserved for composite blocks
// (see `composite_take`).  For object blocks we handle two special
// take-level functions explicitly:
//
//   take union(a, b, c, ...)
//        -- pull N existing collections together.  Semantically the same
//           as the legacy 2-arg form: one TAKE CommandNode per argument
//           is emitted into `lists`, with the first returned as `$$` and
//           the remaining siblings pushed directly.
//
//   take sort(coll, expr, ascend|descend)
//        -- take `coll` as the source, then impose an ordering by `expr`.
//           Represented as a TAKE CommandNode on the collection plus a
//           sibling SortNode on the expression, so downstream passes see
//           the same shape as if the user had written the sort as a
//           separate statement.
take : TAKE take_id                             { $$ = new CommandNode(incrementCounter(), $1,$2); }
     | COLON take_id                            { $$ = new CommandNode(incrementCounter(), "TAKE",$2); }
     | TAKE UNION LPAR union_id_list RPAR
       { // First arg is returned via $$ (pushed by the outer `takes`
         // rule); the remaining args are emitted as sibling TAKEs.
         Expr* first = unionArgs.front();
         $$ = new CommandNode(incrementCounter(), "TAKE", first);
         for(std::size_t i = unionArgs.size(); i > 1; --i) {
           lists.push_back(new CommandNode(incrementCounter(), "TAKE", unionArgs[i-1]));
         }
         unionArgs.clear(); }
     | COLON UNION LPAR union_id_list RPAR
       { Expr* first = unionArgs.front();
         $$ = new CommandNode(incrementCounter(), "TAKE", first);
         for(std::size_t i = unionArgs.size(); i > 1; --i) {
           lists.push_back(new CommandNode(incrementCounter(), "TAKE", unionArgs[i-1]));
         }
         unionArgs.clear(); }
     | TAKE SORT LPAR id COMMA chain COMMA ASCEND RPAR
       { lists.push_back(new CommandNode(incrementCounter(), "TAKE", $4));
         $$ = new SortNode(incrementCounter(), "SORT", $6, "ascend");
         std::cout << "take sort ascend: " << $4->getId() << "\n"; }
     | TAKE SORT LPAR id COMMA chain COMMA DESCEND RPAR
       { lists.push_back(new CommandNode(incrementCounter(), "TAKE", $4));
         $$ = new SortNode(incrementCounter(), "SORT", $6, "descend");
         std::cout << "take sort descend: " << $4->getId() << "\n"; }
     | COLON SORT LPAR id COMMA chain COMMA ASCEND RPAR
       { lists.push_back(new CommandNode(incrementCounter(), "TAKE", $4));
         $$ = new SortNode(incrementCounter(), "SORT", $6, "ascend"); }
     | COLON SORT LPAR id COMMA chain COMMA DESCEND RPAR
       { lists.push_back(new CommandNode(incrementCounter(), "TAKE", $4));
         $$ = new SortNode(incrementCounter(), "SORT", $6, "descend"); }
     ;

// Two-or-more IDs separated by commas.  Matches `take union(a, b)`,
// `take union(a, b, c, d)`, etc., but NOT a single bare id (which is
// handled by `take_id`) -- requiring two-plus prevents `take union(x)`
// from parsing as a meaningless unary union.
union_id_list : id COMMA id                     { unionArgs.push_back($1); unionArgs.push_back($3); $$ = $1; }
              | union_id_list COMMA id          { unionArgs.push_back($3); $$ = $1; }
              ;

take_id : id                                    { $$ = $1; }
        | id LPAR id_list RPAR                  { $$ = $1; Expr* cn = new CommandNode(incrementCounter(),"TAKE",$3); lists.push_back(cn); }
        | id id_list                            { $$ = new VarNode(incrementCounter(),"ID",$1->getId(),$2->getId(), "", {},""); } // for aliases.
        /* Slice / index forms: `take coll[i]`, `take coll[i:j]`, `take
         * coll[i:]` (empty j), `take coll[:j]` (empty i).  The two accessor
         * ints land on the resulting VarNode so downstream passes can read
         * the range back out.  Empty index positions carry the 6213 sentinel
         * from the `index` rule's empty-production alternative. */
        | id LBRACKET index RBRACKET            {
            VarNode* vn = static_cast<VarNode*>($1);
            $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp(),{$3},vn->getType());
          }
        | id LBRACKET index COLON index RBRACKET {
            VarNode* vn = static_cast<VarNode*>($1);
            $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp(),{$3,$5},vn->getType());
          }
        ;

id_list : id_list_params                        { $$ = $1; }
        | id_list_params COMMA id_list          { $$ = $1; }
        ;

id_list_params : id                             { $$ = $1; }
               | num                            { $$ = $1; }
               ;

// A region block may optionally begin with one or more `take <region>`
// statements expressing inheritance: the new region inherits every
// criterion of the named region(s).  We do NOT merge TAKE into the
// generic `criterion` rule -- that would conflict with `object_block`'s
// `takes criteria` since the parser could not decide whether another
// TAKE extends the takes list or starts a new criterion.  Keeping a
// dedicated `region_takes` nonterminal sidesteps the conflict.
region_block : REGION decl_name criteria               { $$ = new RegionNode(incrementCounter(), "REGION", $2, lists); driver.ast.push_back($$); lists.clear(); std::cout << "region: " << $2->getId() << "\n"; }
             | REGION decl_name region_takes criteria  { $$ = new RegionNode(incrementCounter(), "REGION", $2, lists); driver.ast.push_back($$); lists.clear(); std::cout << "region: " << $2->getId() << "\n"; }
             | REGION decl_name region_takes           { $$ = new RegionNode(incrementCounter(), "REGION", $2, lists); driver.ast.push_back($$); lists.clear(); std::cout << "region: " << $2->getId() << "\n"; }
             | HISTOLIST decl_name criteria            { $$ = new RegionNode(incrementCounter(), "HISTOLIST", $2, lists); driver.ast.push_back($$); lists.clear(); std::cout << "histo: " << $2->getId() << "\n"; }
             ;

region_takes : region_take                      { lists.push_back($1); }
             | region_take region_takes         { lists.push_back($1); }
             ;

region_take : TAKE decl_name                    { $$ = new CommandNode(incrementCounter(), "TAKE", $2); std::cout << "region take: " << $2->getId() << "\n"; }
            ;

// -----------------------------------------------------------------------------
//  Composite block
//
//  A composite block builds candidate tuples from one or more existing
//  collections via a combinator.  Body lines can be the usual criteria
//  (select/reject/define), plus an optional derived candidate declared
//  with `object <name> = <expr>`.
//
//  The first production (`COMPOSITE id composite_take composite_body`) is
//  the new canonical form:
//      composite Zcands
//        take disjoint(leptons l1, leptons l2)
//        select l1.charge + l2.charge == 0
//        object Z = l1 + l2
//        select mass(Z) [] 80 100
//
//  The second production (`COMPOSITE id takes criteria`) is the legacy
//  form used by e.g. CMS-SUS-16-041_Delphes.adl:
//      composite OSdileptons
//        take leptons l1, l2
//        select l1.pdgID + l2.pdgID == 0
//  It follows the same shape as an `object` block and is kept for back
//  compat -- in that case there are no named bindings captured.
// -----------------------------------------------------------------------------
composite_block : COMPOSITE decl_name composite_take composite_body
                  { auto* n = new CompositeNode(incrementCounter(), "COMPOSITE",
                                                $2, compositeCombinator,
                                                compositeBindings, lists);
                    driver.ast.push_back(n);
                    lists.clear();
                    compositeBindings.clear();
                    compositeCombinator.clear();
                    $$ = n;
                    std::cout << "composite: " << $2->getId() << "\n"; }
                | COMPOSITE decl_name composite_take
                  { auto* n = new CompositeNode(incrementCounter(), "COMPOSITE",
                                                $2, compositeCombinator,
                                                compositeBindings, lists);
                    driver.ast.push_back(n);
                    lists.clear();
                    compositeBindings.clear();
                    compositeCombinator.clear();
                    $$ = n;
                    std::cout << "composite: " << $2->getId() << "\n"; }
                | COMPOSITE decl_name takes criteria
                  { // legacy form: `take leptons l1, l2` with no combinator.
                    auto* n = new CompositeNode(incrementCounter(), "COMPOSITE",
                                                $2, std::string(),
                                                compositeBindings, lists);
                    driver.ast.push_back(n);
                    lists.clear();
                    compositeBindings.clear();
                    compositeCombinator.clear();
                    $$ = n;
                    std::cout << "composite (legacy): " << $2->getId() << "\n"; }
                | COMPOSITE decl_name takes
                  { auto* n = new CompositeNode(incrementCounter(), "COMPOSITE",
                                                $2, std::string(),
                                                compositeBindings, lists);
                    driver.ast.push_back(n);
                    lists.clear();
                    compositeBindings.clear();
                    compositeCombinator.clear();
                    $$ = n;
                    std::cout << "composite (legacy): " << $2->getId() << "\n"; }
                ;

composite_take : TAKE combinator LPAR binding_list RPAR
                 { compositeCombinator = $2; }
               | COLON combinator LPAR binding_list RPAR
                 { compositeCombinator = $2; }
               ;

composite_body : composite_stmt composite_body { lists.push_back($1); }
               | composite_stmt                { lists.push_back($1); }
               ;

// A composite-body statement can be any ordinary criterion, or a derived
// candidate declaration of the form `object <name> = <expr>`, or a local
// define.  Derived candidates show up in the AST as ordinary DefineNodes
// so that downstream passes can treat them uniformly.
composite_stmt : criterion                              { $$ = $1; }
               | OBJECT id ASSIGN condition
                 { $$ = new adl::DefineNode(incrementCounter(), "DEFINE", $2, $4);
                   std::cout << "composite derived: " << $2->getId() << "\n"; }
               | DEFINE id ASSIGN condition
                 { $$ = new adl::DefineNode(incrementCounter(), "DEFINE", $2, $4);
                   std::cout << "composite define: " << $2->getId() << "\n"; }
               | DEFINE id COLON condition
                 { $$ = new adl::DefineNode(incrementCounter(), "DEFINE", $2, $4);
                   std::cout << "composite define: " << $2->getId() << "\n"; }
               ;

/* Composite-style `take <combinator>(bindings...)`.  UNION is *not* listed
 * here: the object-block rule `take : TAKE UNION LPAR union_id_list RPAR`
 * (variadic union-of-collections, used by e.g. CMS-SUS-21-006) wins the
 * conflict on `take UNION (...`, which makes a composite-combinator UNION
 * unreachable.  Composites in practice use `disjoint` / `cartesian`; users
 * who want a union still write it at object-block level. */
combinator : DISJOINT                           { $$ = "disjoint"; }
           | CARTESIAN                          { $$ = "cartesian"; }
           ;

// A binding is `collection [alias]`.  Alias is empty when omitted.
binding : id
          { compositeBindings.push_back(
              CompositeNode::Binding{$1->getId(), ""}); }
        | id id
          { compositeBindings.push_back(
              CompositeNode::Binding{$1->getId(), $2->getId()}); }
        ;

binding_list : binding                          {}
             | binding COMMA binding_list       {}
             ;

criteria : criterion criteria                   { lists.push_back($1); }
         | criterion                            { lists.push_back($1); }
         ;

criterion : COMMAND chained_cond                { $$ = new CommandNode(incrementCounter(), $1,$2); std::cout << "COMMAND: " << $1 << "\n";}
          | TRIGGER chained_cond                { $$ = new CommandNode(incrementCounter(), $1,$2); }
          | HISTO id COMMA DESC comma_sep       { $$ = new HistoNode(incrementCounter(),$1,$2,$4,histoParamList); histoParamList.clear(); }
          | BIN DESC chained_cond               { $$ = new CommandNode(incrementCounter(), $1, $3); }
          | BIN chained_cond                    { $$ = new CommandNode(incrementCounter(), $1, $2); }
          | WEIGHT id id LPAR function RPAR     { $$ = new CommandNode(incrementCounter(), $1, $2);}
          | WEIGHT id num                       { $$ = new CommandNode(incrementCounter(), $1, $2);}
          | WEIGHT id id                        { $$ = new CommandNode(incrementCounter(), $1, $2);}
          // `sort <expr> ascend|descend` -- reorder candidates in a
          // composite or reorder an object collection in a region.
          | SORT chained_cond ASCEND            { $$ = new SortNode(incrementCounter(), "SORT", $2, "ascend"); std::cout << "sort ascend\n"; }
          | SORT chained_cond DESCEND           { $$ = new SortNode(incrementCounter(), "SORT", $2, "descend"); std::cout << "sort descend\n"; }
          // `bins <var> e0 e1 e2 ...` -- split a region along <var>'s
          // numeric edges.  Edges accumulate into the global binsEdges
          // vector and are transferred into the BinsNode at reduction.
          | BINS id bin_edges                   { $$ = new BinsNode(incrementCounter(), "BINS", $2, binsEdges); binsEdges.clear(); std::cout << "bins: " << $2->getId() << "\n"; }
          | id                                  { $$ = new CommandNode(incrementCounter(),"SELECT",$1); }
          ;

// bin edges are a whitespace-separated run of numbers.  We collect them
// in `binsEdges` and let the `criterion` rule consume/clear the vector.
// Left-recursive so values are pushed in source order -- matches the
// existing `bins : bins num | num` pattern used for histograms.
bin_edges : num                                 { binsEdges.push_back($1->value()); }
          | bin_edges num                       { binsEdges.push_back($2->value()); }
          ;

comma_sep : COMMA comma_sep                     {  }
          | num comma_sep                       { histoParamList.push_back($1); }
          | id comma_sep                        { histoParamList.push_back($1); }
          | function comma_sep                  { histoParamList.push_back($1); }
          | LBRACKET bins RBRACKET comma_sep    { /*histoBinsLists.push_back($1);*/ }
          | num                                 { histoParamList.push_back($1); }
          | id                                  { histoParamList.push_back($1); }
          | LBRACKET bins RBRACKET              { /*histoBinsLists.push_back($1);*/ }
          | function                            { histoParamList.push_back($1); }
          ;

bins : bins num                                 { histoBinsLists.push_back($2); }
     | num                                      { histoBinsLists.push_back($1); }
     ;

chained_cond : LPAR chain RPAR                              { $$ = $2; } // shift/reduce error caused here
             | LPAR chain RPAR logic_op chained_cond        { $$ = new adl::BinNode(incrementCounter(), "LOGICOP",$2,$4,$5); }
             | chain                                        { $$ = $1; }
             | chain QUES chain COLON chain                 { std::cout << "MAKING ITE ASTNODE\n"; $$ = new ITENode(incrementCounter(), "ITE", $1, $3, $5); }
             | chain QUES chain                             { std::cout << "MAKING ITE ASTNODE\n"; $$ = new ITENode(incrementCounter(), "ITE", $1, $3, nullptr); }
             | id range                                     { $$ = new VarNode(incrementCounter(),"ID",$1->getId(),"","",intLists); intLists.clear(); }
             ;

// The right operand of `condition logic_op ...` reaches `chained_cond`
// rather than plain `chain`, so a parenthesised sub-boolean (via the
// existing `chained_cond : LPAR chain RPAR` rule) can appear anywhere
// on the right of `and` / `or`.  That unlocks:
//   select mediumId == 1 or (highPtId == 1 and pt > 200)
//   select X and (Y or Z) and W
// without adding a new LPAR entry point (term keeps owning arithmetic
// parens, chained_cond keeps owning the outermost-paren form).  The
// cycle chained_cond -> chain -> chained_cond is finite at runtime -- a
// non-LPAR right-hand side descends via `chained_cond : chain` as before.
chain : condition                       { $$ = $1; }
      | condition logic_op chained_cond { $$ = new adl::BinNode(incrementCounter(), "LOGICOP",$1,$2,$3); }
      | not condition                   { paramlist.push_back($2); $$ = new adl::FunctionNode(incrementCounter(), "FUNCTION", $1, paramlist); paramlist.clear(); }
      ;

not : NOT                               { $$ = new adl::VarNode(incrementCounter(), "ID", "not", "", "", {},""); }
    ;

condition : expr                        { $$ = $1; }
//          | LPAR expr RPAR              { $$ = $2; }
          | expr compare_op condition   { $$ = new adl::BinNode(incrementCounter(), "COMPAREOP",$1,$2,$3); }
          | expr INCLUSIVE num num      {
                                          Expr* en = $1->clone(incrementCounter());
                                          Expr* comp1 = new adl::BinNode(incrementCounter(), "COMPAREOP",$1,">=",$3);
                                          Expr* comp2 = new adl::BinNode(incrementCounter(), "COMPAREOP",en,"<=",$4);
                                          $$ = new adl::BinNode(incrementCounter(), "LOGICOP",comp1,"AND",comp2);
                                        }
          | expr EXCLUSIVE num num      {
                                          Expr* en = $1->clone(incrementCounter());
                                          Expr* comp1 = new adl::BinNode(incrementCounter(), "COMPAREOP",en,"<=",$3);
                                          Expr* comp2 = new adl::BinNode(incrementCounter(), "COMPAREOP",$1,">=",$4);
                                          $$ = new adl::BinNode(incrementCounter(), "LOGICOP",comp1,"OR",comp2);
                                        }
          ;

compare_op : GT                   { $$ = $1; }
           | LT                   { $$ = $1; }
           | GE                   { $$ = $1; }
           | LE                   { $$ = $1; }
           | EQ                   { $$ = $1; }
           | NE                   { $$ = $1; }
           ;

logic_op : AND                    { $$ = $1; }
         | OR                     { $$ = $1; }
         ;

expr : factor                     { $$ = $1; }
     | factor expr_op expr        { $$ = new adl::BinNode(incrementCounter(), "EXPROP",$1,$2,$3); }
     ;

expr_op : PLUS                    { $$ = $1; }
        | SUBTRACT                { $$ = $1; }
        ;

factor : term                     { $$ = $1; }
       | term factor_op factor    { $$ = new adl::BinNode(incrementCounter(), "FACTOROP",$1,$2,$3); }
       ;

factor_op : MULTIPLY              { $$ = $1; }
          | DIVIDE                { $$ = $1; }
          | POW                   { $$ = $1; }
          ;

term : id_qualifiers              { $$ = $1; }
     | function                   { $$ = $1; std::cout << "FUNCTION CALL\n"; }
     | function dot_op            { $$ = $1; }
     | num                        { $$ = $1; }
     | LPAR expr RPAR             { $$ = $2; } // shift/reduce error caused here.
     ;

id_qualifiers : id_qualifier                  { $$ = $1; }
              | id_qualifier id_qualifiers    {
                  /* Concatenate a base id with a trailing .member (optionally
                   * indexed).  Previously the inner accessor was dropped with a
                   * hard-coded '{}', which made 'dilepton.ll[0]' unparseable.
                   * We now lift the inner VarNode's accessor onto the combined
                   * node so 'dilepton->ll[0]' (via the '->'/'.' alias) survives
                   * all the way to the AST. */
                  VarNode* v2 = static_cast<VarNode*>($2);
                  $$ = new VarNode(incrementCounter(),"ID",$1->getId(),"",v2->getId(), v2->getAccessor(),"");
                  std::cout << "ID list\n";
                }
              ;

id_qualifier : dot_op                                            { $$ = $1; }
            // | dot_op range                                     { $$ = $1; }
             | dot_op LBRACKET index RBRACKET                    {
                  /* '.member[idx]' form -- dot_op returns the inner id's
                   * VarNode, and we attach the index as its accessor so the
                   * id_qualifiers concat rule above can carry it up. */
                  VarNode* vn = static_cast<VarNode*>($1);
                  $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp(),{$3},vn->getType());
                }
             | id                                                { $$ = $1; }
             | id LBRACKET index RBRACKET                        { VarNode* vn = static_cast<VarNode*>($1); $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp(),{$3},vn->getType()); }
             | id UNDERSCORE index COLON index                   { VarNode* vn = static_cast<VarNode*>($1); $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp(),{$3, $5},vn->getType()); }
             | id UNDERSCORE index                               { VarNode* vn = static_cast<VarNode*>($1); $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp(),{$3},vn->getType()); }
             | id LBRACKET index COLON index RBRACKET            { VarNode* vn = static_cast<VarNode*>($1); $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp(),{$3, $5},vn->getType()); }
             /* | SUBTRACT id UNDERSCORE index COLON index          { VarNode* vn = static_cast<VarNode*>($2); $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp()+"-",{static_cast<int>($4->value()),static_cast<int>($6->value())},vn->getType()); }
             | SUBTRACT id UNDERSCORE index                      { VarNode* vn = static_cast<VarNode*>($2); $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp()+"-",{static_cast<int>($4->value())},vn->getType()); }
             | SUBTRACT id LBRACKET index COLON index RBRACKET   { VarNode* vn = static_cast<VarNode*>($2); $$ = new VarNode(incrementCounter(),"ID",vn->getId(),vn->getAlias(),vn->getDotOp()+"-",{static_cast<int>($4->value()),static_cast<int>($6->value())},vn->getType()); } */
             ;

dot_op : DOT id             { $$ = $2; }
       ;

range : range num           { $$ = $2; intLists.push_back(static_cast<int>($2->value())); }
      | num                 { $$ = $1; intLists.push_back(static_cast<int>($1->value())); }
      ;

boolean : TRUE              { $$ = 1; }
        | FALSE             { $$ = 0; }
        ;

num : int                   { $$ = $1; }
    | real                  { $$ = $1; }

index : SUBTRACT INT        { $$ = -$2; }
      | INT                 { $$ = $1; }
      |                     { $$ = 6213;}
      ;

int : INT                   { $$ = new adl::NumNode(incrementCounter(), "INT", $1); }
    ;

real : REAL                 { $$ = new adl::NumNode(incrementCounter(), "REAL", $1); }
     ;

id : ID                     { $$ = new adl::VarNode(incrementCounter(), "ID", $1, "", "", {},""); std::cout << "ID: " << $1 << "\n"; }
   | THIS                   { $$ = new adl::VarNode(incrementCounter(), "ID", "this", "", "", {},""); std::cout << "ID: this\n"; }
   ;

// `decl_name` is used wherever a declaration wants the full identifier as a
// single name -- region/object/composite/histolist headers.  It glues any
// trailing `_<digits>` runs back onto the base id at parse time so regions
// like `SR3L_1`, `SR3L_2`, ... become one name rather than being split by
// the scanner into `ID(SR3L) UNDERSCORE INT(1)`.
//
// This only widens *declaration* contexts.  In expression contexts we still
// use plain `id`, so the legacy `<coll>_<digits>` slice form (`goodJets_1`,
// `METLV_0`) keeps tokenising as `id UNDERSCORE index` and feeds the
// existing id_qualifier rule.
decl_name : id                          { $$ = $1; }
          | decl_name UNDERSCORE INT    {
                VarNode* vn = static_cast<VarNode*>($1);
                std::string combined = vn->getId() + "_" + std::to_string($3);
                $$ = new VarNode(incrementCounter(), "ID", combined, "", "", {},"");
                std::cout << "ID: " << combined << "\n";
            }
          ;
%%

void adl::Parser::error(const location_type& l, const std::string& msg) {
    std::cerr << "ERROR: line " << incrementCounter() << " : " << msg << "\n";
    std::cerr << " : Last token was " << scanner.YYText() << "\n";
}
