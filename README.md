# Regex Repl

A simple C++ program which creates a series of regular expression classes which can be simplified. Supports toString() methods,
parses simple regular expressions, simplifying those expressions if desired, matches regular expressions to strings and allows
the user to create and store regular expressions and construct new expressions from those old ones.

## Prerequisites & Installation

The source code may be directly compiled with your preferred C++ compiler. Ensure you compile it using the C++17 standard. Alternatively,
the compiled executable exists in a Docker image ([Docker repository](https://hub.docker.com/repository/docker/atticus76/docker-ec/general)).
If you have Docker installed on your computer, you can pull and run the image in interactive mode to interact with the terminal of the running 
container's virtual machine.

```bash
docker pull atticus76/docker-ec:latest
docker run -it --rm atticus76/docker-ec:latest
```

## Usage

The REPL features a series of different commands, all of which can be listed using the `help` command. To exit the program, enter the `q` command.

```cpp
// commands
// -----------------------------------------------------------------------
//  var <name> <exp>          store a regex under a name
//  print <exp>               print the regex as written
//  simplify <exp>            print the simplified regex
//  matches <exp> <str>       does the regex match the whole string?
//  contains <exp> <str>      does the regex match some substring?
//  vars                      list stored variables
//  help                      list commands
//  q                         quit
// <exp> and <str> are either \"quoted text\" or a variable name.
// Inside quotes, \" is a literal quote and \\ a literal backslash.
// Examples:  var x "a | b"    matches x "b"    contains "ab" "xx ab yy"
```

## Contributing & License

Thanks to my professors, Parteek Kumar and Thomas Gilray for providing me the extra credit opportunity to create a simple script that utilizes a
docker image, as well as this interesting coding problem.
