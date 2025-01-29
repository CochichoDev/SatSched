CC=gcc
RM=rm

SRCDIR:=src
BINDIR:=bin
INCLUDEDIR:=include cJSON
LIBDIR:=cJSON $(wildcard modules/*)

TARGET:=satsched

SRCs:=$(wildcard $(SRCDIR)/*)
OBJs:=$(foreach src,$(SRCs),$(patsubst $(SRCDIR)/%.c,$(BINDIR)/%.o,$(src)))

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJs)
	$(CC) $(foreach libdir,$(LIBDIR),-L$(libdir)) $^ -o $(BINDIR)/$@  -lmodule -l:libcjson.a

$(BINDIR)/%.o: $(SRCDIR)/%.c
	$(CC) -Wall $(foreach includedir,$(INCLUDEDIR),-I$(includedir)) -g -c $< -o $@

clean:
	$(RM) $(BINDIR)/*
