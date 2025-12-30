lib-csv: lib-csv.o
	gcc -Wall lib-csv.c -o $@ -lm

clean:
	rm -rf lib-csv *.o