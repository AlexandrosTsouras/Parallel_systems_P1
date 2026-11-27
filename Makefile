	CC=gcc
	CFLAGS = -pthread 
	LDLIBS= -lm
all: E1 E2 E3 E4 E5
E1:Project1_ex1.c
		$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

E2: Project1_ex2.c
		$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

E3: Project1_ex3.c
		$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

E4: Project1_ex4.c
		$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
E5: Project1_ex5.c
		$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)