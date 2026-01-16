EXE=htproxy

SRCS = main.c

$(EXE): main.c core.h proxy.c linkedlist.c
	cc -O3 -Wall -o $(EXE) core.h proxy.c linkedlist.c $<

format:
	clang-format -style=file -i *.c

clean:
	rm -f $(EXE) $(SRCS:.c=.o)