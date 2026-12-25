# CLION
CLION is a compiled programming language based on Finite State Machines (FSMs). It relies on the idea of states, which are transition between to create a program.

# CLION-25-1 Specification

## CLION syntax expressions:
`<>`: Anything between angled brackets is a list of available options. `|` is used to separate keywords, e.g. we could say that to write to stdout, use `KEYWORD<print|println>. 

`[ ]`: Anything between square brackets is an identifier. This is used for assignment or declarations, e.g. for `int x = 10;` the left hand side would be written as `<int> [x] EQUALS`

A type outside any brackets means an expression that evaluates to that type, for example 

`int x = 10;` would be written as `<int> [x] EQUALS int`. More generally, `[...]` means any valid identifier.

`TYPE` means any type as long as it is consistent, so for example we could generalise the above:

`<TYPE> [x] EQUALS TYPE`

`{` and `}` represent a scope, which is any set of valid functions and keywords (except another scope).

`*` means optional, for example `<global><const>*` could be evaluated as `global` or `global const` 

## States
States in CLION are blocks of code that can be transitioned between. These are based on the states in a finite state machine. A state may contain anything within it except another scoped declaration (another state or a signal). A state is delimited by `{}` surrounding the code within the state. A state may ends with `} SEMICOLON*`

Accept and reject states are finishing states where the program exists. They are marked using the `accept` and `reject` keywords accordingly. Accept indicates that a program has finished successfully, reject indicates it hasn't. It is not possible to call the `exit()` function outside an accept or reject state.

There may only be 1 entrypoint state in a program, which defines the beginning of program execution. By default, it is possible to transition to the entrypoint state from another state. The entrypoint state may have the keyword `notransition` after it, which blocks transitioning back to this state. While this can be placed on any state, making a normal state `notransition` would make the state inaccessible. Transitioning to a `notransition` state is a compile-time error.

Alternatively, the `oneshot` keyword can be specified which will throw an error if the state is transitioned to more than once. This is a runtime error.

All states (with the exception of accept or reject) must contain a transition statement. The general syntax expression for the state keywords is:

`<state|entrypoint|accept|reject> [identifier] <notransition|oneshot>* {
	…
}`

where identifier is the name of the scope being declared.

## Builtin Functions

CLION has several builtin functions available to use. Note that functions cannot be called in the global scope, and may only be called within a state (of any kind), or a signal. CLION also doesn't like return values of functions. This is just a paradigm of the language, that functions are not used to return values. 

### `print` & `println`

To write to stdout, use the following syntax:

`<print|println> ( int|float|str )`

The `print` function will not output \n at the end of the string, `println` will. Other than this, there is no difference between the implementation of the functions. CLION can also evaluate functions arguments at runtime/compile-time, for example:

print(2+2*(3-1))

Will output 6.

### `readinto`

To read from stdin, use the following syntax:

`<readinto> LBRACKET [identifier] RBRACKET`

The argument is the identifier to read into, which must already be defined. For example:

```
entrypoint main(){
	readinto(x);
}
```
Will throw an error as `x` is not defined. The proper way to use `readinto` is:

```
entrypoint main(){
	string x;
	readinto(x);
}
```

## Transitions
To move between states, use the `transition` keyword. This has the following syntax:

`<transition> [...] (<when> TYPE COMPARISON TYPE)*`

Note that the types of the LHS and the RHS must match. Writing the statement with the when block removed, e.g. transition state2; will always transition with no condition.
