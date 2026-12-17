
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <unistd.h>

#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "ir.h"

static char *read_source_file(const char *filename)
{
    FILE *file = fopen(filename, "rb");

    if (!file) {
        perror(filename);
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        perror("File seek");
        fclose(file);
        return NULL;
    }

    long size = ftell(file);

    if (size < 0) {
        perror("File size");
        fclose(file);
        return NULL;
    }

    rewind(file);

    char *source = malloc((size_t)size + 1);

    if (!source) {
        fprintf(stderr, "Error: Memory allocation failed.\n");
        fclose(file);
        return NULL;
    }

    size_t bytes = fread(source, 1, (size_t)size, file);

    if (bytes != (size_t)size) {
        fprintf(stderr, "Error: Could not read complete source file.\n");
        free(source);
        fclose(file);
        return NULL;
    }

    source[bytes] = '\0';
    fclose(file);

    return source;
}

static int run_command(char *const arguments[])
{
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return 0;
    }

    if (pid == 0) {
        execvp(arguments[0], arguments);
        perror(arguments[0]);
        _exit(127);
    }

    int status;

    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            perror("waitpid");
            return 0;
        }
    }

    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static int check_lexical_errors(const char *source)
{
    Lexer lexer;
    lexer_init(&lexer, source);

    int errors = 0;
    Token token;

    printf("\n========== LEXICAL ANALYSIS ==========\n");

    do {
        token = lexer_next_token(&lexer);

        printf("%-20s %-15s Line: %d Column: %d\n",
               token_type_name(token.type),
               token.lexeme,
               token.line,
               token.column);

        if (token.type == TOKEN_ERROR) {
            fprintf(stderr,
                    "Lexical error at line %d, column %d: '%s'\n",
                    token.line, token.column, token.lexeme);
            errors++;
        }

    } while (token.type != TOKEN_EOF);

    if (errors > 0) {
        fprintf(stderr, "Lexical analysis failed: %d error(s).\n",
                errors);
        return 0;
    }

    printf("Lexical analysis successful.\n");
    return 1;
}

int main(int argc, char *argv[])
{
    const char *source_file = NULL;
    const char *output_file = "output/program";

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: -o requires an output filename.\n");
                return 1;
            }
            output_file = argv[++i];
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return 1;
        } else if (source_file == NULL) {
            source_file = argv[i];
        } else {
            fprintf(stderr, "Unexpected argument: %s\n", argv[i]);
            return 1;
        }
    }

    if (!source_file) {
        fprintf(stderr,
                "Usage: ./minilang <source-file> [-o output-file]\n");
        return 1;
    }

    char assembly_file[1024];
    char object_file[1024];

    if (snprintf(assembly_file, sizeof(assembly_file),
                 "%s.asm", output_file) >= (int)sizeof(assembly_file) ||
        snprintf(object_file, sizeof(object_file),
                 "%s.o", output_file) >= (int)sizeof(object_file)) {
        fprintf(stderr, "Error: Output path is too long.\n");
        return 1;
    }

    if (mkdir("output", 0755) != 0 && errno != EEXIST) {
        perror("Creating output directory");
        return 1;
    }

    printf("\n====================================\n");
    printf("        MINI-LANG COMPILER\n");
    printf("====================================\n");

    char *source = read_source_file(source_file);

    if (!source) {
        return 1;
    }

    if (!check_lexical_errors(source)) {
        free(source);
        return 1;
    }

    printf("\n========== SYNTAX ANALYSIS ==========\n");

    Parser parser;
    parser_init(&parser, source);

    Stmt *program = parser_parse_program(&parser);

    if (parser.had_error || !program) {
        fprintf(stderr, "Syntax analysis failed.\n");
        free_stmt(program);
        free(source);
        return 1;
    }

    printf("Syntax analysis successful.\n");

    printf("\n========== SEMANTIC ANALYSIS ==========\n");

    if (!semantic_analyze(program)) {
        fprintf(stderr, "Semantic analysis failed.\n");
        free_stmt(program);
        free(source);
        return 1;
    }

    printf("Semantic analysis successful.\n");

    printf("\n========== INTERMEDIATE CODE ==========\n");

    if (!ir_generate(program, assembly_file)) {
        fprintf(stderr, "Intermediate-code or assembly generation failed.\n");
        free_stmt(program);
        free(source);
        return 1;
    }

    printf("\nAssembly generation successful: %s\n", assembly_file);

    printf("\n========== ASSEMBLING ==========\n");

    char *nasm_args[] = {
        "nasm", "-f", "elf64",
        assembly_file, "-o", object_file, NULL
    };

    if (!run_command(nasm_args)) {
        fprintf(stderr, "NASM assembly failed.\n");
        free_stmt(program);
        free(source);
        return 1;
    }

    printf("Assembly completed: %s\n", object_file);

    printf("\n========== LINKING ==========\n");

    char *gcc_args[] = {
        "gcc", "-no-pie",
        object_file, "-o", (char *)output_file, NULL
    };

    if (!run_command(gcc_args)) {
        fprintf(stderr, "Linking failed.\n");
        free_stmt(program);
        free(source);
        return 1;
    }

    printf("Executable generated: %s\n", output_file);

    printf("\nCompilation completed successfully.\n");

    free_stmt(program);
    free(source);

    return 0;
}
