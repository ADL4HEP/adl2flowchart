CC=clang++
YACC=bison
LEX=flex

LFILE=scanner.l
YFILE=parser.y
LCPP=Scanner.cpp
YCPP=Parser.cpp
YHPP=Parser.h
MAIN=main.cpp
DH=driver.h
DCPP=driver.cpp
EXTFUN=external_functions.cpp
ASTHPP=ast.hpp
SEMCHH=semantic_checks.h
SEMCHCPP=semantic_checks.cpp
LOCHH=location.hh
CLDEFS=cutlang_declares.h
CLDEFSCPP=cutlang_declares.cpp

EXE=adl2flowchart

all: $(EXE)

$(EXE): $(YCPP) $(LCPP) $(MAIN) $(DCPP) $(EXTFUN) $(ASTHPP) $(SEMCHH) $(SEMCHCPP) $(DH) $(CLDEFS)
	@$(CC) -g -std=c++17 $(MAIN) $(DCPP) $(LCPP) $(YCPP) $(EXTFUN) $(SEMCHCPP) $(CLDEFSCPP) -o $(EXE)

# The grammar carries a set of preexisting LALR(1) shift/reduce and
# reduce/reduce conflicts that bison resolves in the expected way (shift,
# earlier rule).  Silence the counter warnings so clean builds stay quiet;
# any *new* structural warnings (useless rule, undefined symbol, ...) still
# print.
$(YCPP): $(YFILE)
	@$(YACC) -Wno-conflicts-sr -Wno-conflicts-rr $(YFILE)

$(LCPP): $(LFILE)
	@$(LEX) $(LFILE)


clean:
	@rm -f $(LCPP) $(YCPP) $(YHPP) ../$(EXE) $(LOCHH) $(EXE)
