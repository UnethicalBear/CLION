entrypoint my_state_0 {
    print("Enter 'hello' to end the program");

    transition my_state_1;
}

state my_state_1 {
    user_input = read();

    transition my_state_2 when user_input == "hello"
    transition my_state_1;
}


accept my_state_2 {
    print("Ending the program!")
}
