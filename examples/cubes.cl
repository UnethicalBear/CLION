global int x;

accept s {
	println("That's right! Ending the program!");
	exit(0);
}

state getinput {
	readinto(x);

	transition s when x == 3;

	print("Not quite! That cubed is: ");
	println(x*x*x);
	transition getinput;
}

entrypoint main {
	println("What number, when cubed is '27'? ");

	transition getinput;
}
