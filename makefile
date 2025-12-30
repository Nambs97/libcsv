lib-csv: lib-csv.o
	gcc -Wall lib-csv.c -o $@

clean:
	rm -rf lib-csv *.o