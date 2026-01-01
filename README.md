# Lambda Interpreter

A minimal untyped λ-calculus interpreter written in modern C++.

It parses named lambda expressions, lowers them to de Bruijn indices, and
evaluates them using normal order or applicative order semantics. Both a
compiler-style CLI and an interactive REPL are provided.

## Features

- Named λ-calculus syntax
    - Both backslash (`\x. x`) and lambda sign (`λx. x`) are supported
- De Bruijn index lowering (capture-free semantics)
- β-reduction with correct substitution and shifting
- Normal order and applicative order evaluation
- Interactive REPL

## Project Structure
```
.
├── CMakeLists.txt
├── README.md
├── main.cpp
├── repl.cpp
└── src
    ├── debruijn.h
    ├── interpreter.h
    ├── parser.h
    ├── pipeline.h
    ├── pretty.h
    └── tokenizer.h
```


## Build

Direct build without CMake:
```
clang++ -std=c++20 main.cpp -o lambda_interpreter
clang++ -std=c++20 repl.cpp -o lambda_repl
```
Build with CMake:
```
mkdir build
cd build
cmake ..
cmake --build .
```

## Usage

CLI:
```
./lambda_interpreter "(λx. x) y"
./lambda_interpreter "(λx. x) y" --app
```

REPL:
```
./lambda_repl
```
Exit with :q or :quit.

## REPL Example
```
> (λa.λb.b) a
(\x.x)
> (λx.x) c
c
```
