/*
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
*/


global const int x = 1+2;

global const int y = 2 * (3 + 1);

global const int z = y * x;

/*

print(2+2);
global const int x = 10 + 2 * 2;        // KEYWORD KEYWORD TYPE RAW_TOK

global int x = 10;              // KEYWORD TYPE RAW_TOKEN

const int x = 10;               // KEYWORD TYPE RAW_TOKEN
int x = 10;                     // TYPE RAW_TOKEN

*/