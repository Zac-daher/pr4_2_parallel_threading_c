all: pr4_p

pr4_p: pr4_p.c
	gcc -Wall -g -o pr4_p pr4_p.c -lcrypto -lpthread
clean:
	rm -f pr4_p
test: pr4_p
	./pr4_p transactions2.csv

test_valgrind: pr4_p 
	valgrind --leak-check=full ./pr4_p transactions2_short.csv 4