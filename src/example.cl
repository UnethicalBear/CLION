global x = 0;

signal my_signal {
	print("State transitioned!");
}

state my_state_1 {
	emit my_signal;
	
	await KeyPress(KEY_ENTER);

	transition my_state_2; 		// no condition so always translate
}

accept my_state_2 {
	print("done!");
}

entrypoint my_state_0 {
	x = read("enter 1 to continue: ")

	transition my_state_1 when x=1;	// transition to my_state_1 if condition is true
	transition my_state_0 when x!=1;      // loopback
}
