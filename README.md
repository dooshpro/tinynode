# tinynode

a smol puzzle game for the terminal. u get a grid
of tiny nodes, each running a few lines of assembly. wire em together so the right numbers come out the other end.

![cover](img/cover.png)

the manual is in `docs/man.pdf`

## build and run

    make
    ./tinynode

needs gcc (or clang) and make. linux only. it needs a utf-8
terminal of at least 80 x 24 and has to be started from this folder, so
it can find `puzzles/`.

ur code and best scores are saved in `~/.tinynode/`

## puzzles

puzzles are text files in `puzzles/`. look at any `.puz` file to see
the format.

## debug flags

    ./tinynode --version
    ./tinynode --parse file
    ./tinynode --net cycles file...
    ./tinynode --grid WxH cycles file...
    ./tinynode --puzzle puzzle.puz cycles file...
    ./tinynode --ui puzzle.puz file...