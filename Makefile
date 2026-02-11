all: main.o	
	clang++ -pthread -o a.out $<		

debug: main_debug.o
	clang++ -pthread -o b.out $<

main.o: main4.cpp
	clang++ -c -pthread -o $@ $<

main_debug.o: main4.cpp
	clang++ -g -O0 -c -pthread -o $@ $<

clean:
	rm *.out *.o
	clear