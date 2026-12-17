# Mini-lang Compiler

A small compiler implemented in C that translates Mini-lang source programs into Linux x86-64 executable programs using NASM assembly.

## 1. Features

- Lexical analysis and token generation
- Syntax analysis and Abstract Syntax Tree (AST) generation
- Semantic analysis and symbol-table management
- Three Address Code (TAC) generation
- Constant folding
- Constant propagation
- NASM x86-64 assembly generation
- Integer arithmetic
- Floating-point arithmetic using SSE2
- Comparison operators
- Conditional statements (`if`, `else`)
- Loops (`while`)
- Input and output (`read`, `write`)

## 2. Supported Data Types

- `int`
- `float`

## 3. Supported Operators

Arithmetic:
- `+`
- `-`
- `*`
- `/`

Comparison:
- `==`
- `!=`
- `<`
- `<=`
- `>`
- `>=`

## 4. Requirements

The following tools are required:

- GCC compiler
- NASM assembler
- GNU Make
- Linux x86-64 environment

## 5. Building the Compiler

Navigate to the project directory and execute:

```bash
make
```

This compiles the compiler executable named `minilang`.

## 6. Compiling Mini-lang Programs

Compile a source file:

```bash
./minilang examples/test.mini
```

By default, the compiler generates:

- `output/program.asm` — generated NASM assembly.
- `output/program.o` — assembled object file.
- `output/program` — final executable.

Run the generated program:

```bash
./output/program
```

### Specifying a Custom Output

A custom executable path can be provided using `-o`:

```bash
./minilang examples/test.mini -o output/my_program
```

The compiler generates:

- `output/my_program.asm`
- `output/my_program.o`
- `output/my_program`

Run it using:

```bash
./output/my_program
```

The parent directory of a custom output path must already exist.

## 7. Testing

The project includes standalone parser and semantic tests, as well as an automated integration test suite.

### Parser Test

Build:

```bash
make parser-test
```

Run:

```bash
./build/parser_test examples/advanced_float_test.mini
```

This checks parsing, AST generation, semantic analysis, intermediate-code generation, optimization and assembly generation.

### Semantic Test

Build:

```bash
make semantic-test
```

Run:

```bash
./build/semantic_test
```

This tests symbol-table operations and duplicate variable declaration handling.

### Automated Integration Tests

Run:

```bash
make test
```

The automated suite checks:

- Integer and floating-point integration.
- Floating-point arithmetic and input.
- Duplicate declaration rejection.
- Undeclared variable rejection.
- Syntax error detection.
- Invalid character detection.

### Cleaning Generated Files

Run:

```bash
make clean
```

This removes the compiler executable, test build directory and default generated output files.

## 8. Example Mini-lang Program

```c
int quantity = 5;
float price = 12.5;

float total = quantity * price;

if (total >= 50.0) {
    write(total);
} else {
    write(0);
}

int counter = 1;

while (counter <= 3) {
    write(counter);
    counter = counter + 1;
}
```

Expected output:

```text
62.5
1
2
3
```

## 9. Compiler Architecture

The compiler consists of the following stages:

1. **Lexical Analysis:** Converts source code into tokens.
2. **Syntax Analysis:** Checks program syntax and constructs an Abstract Syntax Tree.
3. **Semantic Analysis:** Checks variable declarations, scopes and type compatibility.
4. **Intermediate Code Generation:** Converts the AST into Three Address Code.
5. **Optimization:** Performs constant folding and constant propagation.
6. **Code Generation:** Translates optimized intermediate code into NASM assembly.
7. **Assembly and Linking:** NASM assembles the generated code, and GCC links the object file to produce an executable.

## 10. Project Structure

```text
Mini_langCompiler/
├── src/
│   ├── main.c
│   ├── lexer.c
│   ├── lexer.h
│   ├── parser.c
│   ├── parser.h
│   ├── ast.c
│   ├── ast.h
│   ├── semantic.c
│   ├── semantic.h
│   ├── ir.c
│   ├── ir.h
│   ├── optimizer.c
│   ├── optimizer.h
│   ├── codegen.c
│   ├── codegen.h
│   ├── parser_test.c
│   └── semantic_test.c
├── examples/
├── tests/
│   └── run_tests.sh
├── output/
├── build/
├── Makefile
└── README.md
```

## 11. Current Limitations

- Supports only integer and floating-point numeric types.
- Does not support functions or user-defined procedures.
- Does not support arrays or strings.
- Does not have a Boolean data type.
- Does not support logical operators such as `&&` and `||`.
- Optimization does not include full data-flow analysis or dead-code elimination.
- Variable declarations currently require initializers.
- Nested-scope variable shadowing is not guaranteed to work correctly in the backend.
- Targets Linux x86-64 systems.

## 12. Conclusion

Mini-lang demonstrates the implementation of a basic compiler, covering lexical analysis, syntax analysis, semantic analysis, intermediate representation, optimization, assembly generation, assembling and linking.

The project demonstrates how a high-level source program can be transformed into a native executable through a sequence of compiler stages.

**Project:** Mini-lang Compiler  
**Implementation Language:** C  
**Target Architecture:** Linux x86-64  
**Assembly Format:** NASM
