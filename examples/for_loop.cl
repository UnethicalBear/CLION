global int x = 0;

entrypoint main {
    x++;
    println(x);

    transition main when x < 10;
}