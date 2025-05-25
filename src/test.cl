#include test2.cl

global int x = 0;

entrypoint main {
	println(x);
	
	x++;
	
	transition test_state when x == 10;
	transition main;
}
