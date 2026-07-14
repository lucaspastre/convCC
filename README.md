# ConvCC

**ConvCC** is a compiler for the **ConvCC-2026-1** language, developed in C++. The project implements the main stages of the compilation process, including lexical analysis, syntax analysis, semantic analysis, and intermediate code generation.

Given an input file containing a program written in the language, the compiler validates its structure, detects possible errors, and, when compilation succeeds, produces the intermediate representations generated throughout the compilation process.

## Requirements

- g++ (C++17)
- make

## Build

```bash
make
```

Builds the `convcc` executable.

## Usage

```bash
./convcc path/to/input_file.txt
```

## Running Tests

Main test programs:

```bash
make program_1
make program_2
make program_3
```

Run a specific test (any `.txt` file inside the `tests/` directory):

```bash
make <test-name>
```

Example:

```bash
make else-sem-if
```

Run all available tests:

```bash
make run-tests
```

## Clean

```bash
make clean
```

Removes the generated executable and object files.
