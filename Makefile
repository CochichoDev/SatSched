CC=gcc
RM=rm

SRCDIR:=src
BINDIR:=bin
INCLUDEDIR:=include cJSON
LIBDIR:=cJSON

TARGET:=satsched 

SRCs:=$(wildcard $(SRCDIR)/*)
OBJs:=$(foreach src,$(SRCs),$(patsubst $(SRCDIR)/%.c,$(BINDIR)/%.o,$(src)))

.PHONY: all clean docker

all: $(TARGET)

$(TARGET): $(OBJs)
	$(CC) $(foreach libdir,$(LIBDIR),-L$(libdir)) $^ -o $(BINDIR)/$@  -l:libcjson.a
	$(CC) -shared -fPIC -Wall -o injections/custom_func.so injections/main.c

$(BINDIR)/%.o: $(SRCDIR)/%.c
	$(CC) -Wall $(foreach includedir,$(INCLUDEDIR),-I$(includedir)) -g -c $< -o $@

docker: all
	docker image rm -f test
	docker build -t test .


clean:
	$(RM) $(BINDIR)/*
