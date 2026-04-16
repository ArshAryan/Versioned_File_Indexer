# Memory-Efficient Versioned File Indexer

Author: Arsh Aryan  
Roll Number: 230203  

---

## Project Overview

This project implements a memory-efficient versioned file indexer in C++ that processes large log files using a fixed-size buffer rather than loading the entire file into memory.

The system incrementally reads the file, extracts alphanumeric words, and builds a word-level index mapping each unique word to its frequency.

Supported queries include:

- Word frequency lookup
- Top-K most frequent words
- Difference in word frequency between two versions

The program demonstrates several C++ concepts including:

- Object-oriented design
- Inheritance
- Runtime polymorphism
- Function overloading
- Templates
- Exception handling

---

## Compilation

Compile the program using a C++17 compatible compiler.

Example using g++:

g++ -std=c++17 230203_Arsh.cpp -o analyzer

This will generate the executable:

analyzer

---

## Running the Program

The program is executed through command-line arguments.

### Word Frequency Query

./analyzer --file dataset_v1.txt --version v1 --buffer 512 --query word --word error

---

### Top-K Query

./analyzer --file dataset_v1.txt --version v1 --buffer 512 --query top --top 10

---

### Difference Query

./analyzer --file1 dataset_v1.txt --version1 v1 
           --file2 dataset_v2.txt --version2 v2 
           --buffer 512 --query diff --word error

---

## Command Line Parameters

--file       Path to input file (single version queries)\
--file1      First file for difference query\
--file2      Second file for difference query\
--version    Version name for single-file queries\
--version1   First version identifier\
--version2   Second version identifier\
--buffer     Buffer size in KB (256-1024)\
--query      Query type: word, top, diff\
--word       Word used in word/diff queries\
--top        Number of results for top-K query

---

## Output

The program prints:

- Version name(s)
- Query result
- Allocated buffer size
- Execution time

Example output:

Version: v1\
Word: error\
Frequency: 5\
Buffer Size: 512 KB\
Execution Time: 0.42 seconds

---

## Implementation Highlights

- Files are processed using a fixed-size buffer.
- Words are extracted as alphanumeric tokens.
- Token matching is case-insensitive.
- Multiple file versions are supported.
- Runtime polymorphism is implemented using a Query base class.

---

## Memory Efficiency

The file is processed incrementally using a buffer whose size is specified at runtime.

Key properties:

- Buffer size must be between 256 KB and 1024 KB
- The entire file is never loaded into memory
- Memory usage depends only on the number of unique words

---

## Additional Documentation

For full system design, class descriptions, and implementation details, refer to the PDF report included in the submission.