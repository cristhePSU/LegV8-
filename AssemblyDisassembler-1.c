/******************************************************************************
* Filename: AssemblyDisassembler-1.c
* Summary: Translate Opcode into LegV8 code
* Author: Cristian Hernandez
* Date: 6/04/24
*******************************************************************************/

// the libraries we use throughout 
#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<math.h>

// the max length that an instruction can be 
#define INSTRUCTION_LENGTH 32

void collectInstructions(const char *filename);
void processInstructions(const char *filename);
void validateAndTranslateInstruction(const char *instruction, int lineNumber);

void translateRFormat(const char *rest, const char *operation);
void translateIFormat(const char *rest, const char *operation);
void translateDFormat(const char *rest, const char *operation);
int binaryToDecimal(const char *bin);
void printError(const char *message, int lineNumber);

int main() {
    
    // stores the name of file to reduce memory having to type it over and over
    const char *filename = "instructions.txt";

    // takes the file and runs them through both functions 
    // to collect and process the instructions and then
    // outputs the results
    collectInstructions(filename);
    processInstructions(filename);
    
    return 0;
}

void collectInstructions(const char *filename) {

    // puts the file in write mode 
    FILE *file = fopen(filename, "w");
    if (!file) {
        perror("Unable to open file");
        exit(EXIT_FAILURE);
    }

    // +1 to account for blankspace
    char instruction[INSTRUCTION_LENGTH + 1];
    //infinite loop until break condition
    while (1) {
        printf("Enter a 32-bit instruction (or 'done' to finish): ");
        // takes input and checks if its 32 digits long or if done is input
        scanf("%32s", instruction);
        if (strcmp(instruction, "done") == 0) break;
        if (strlen(instruction) != INSTRUCTION_LENGTH) {
            printf("Error: Instruction must be 32 bits long.\n");
            continue;
        }
        // stores the input into the file
        fprintf(file, "%s\n", instruction);
    }

    fclose(file);
}

void processInstructions(const char *filename) {
    // Opens the file for reading
    FILE *file = fopen(filename, "r");  
    if (!file) {
        perror("Unable to open file");
        exit(EXIT_FAILURE);
    }

    char instruction[INSTRUCTION_LENGTH + 1];
    // line number used for debugging and error report
    int lineNumber = 0; 

    // loops to remove the blankspace at the end of each input
    while (fgets(instruction, sizeof(instruction), file)) {
        lineNumber++;
        size_t len = strlen(instruction);
        if (len > 0 && instruction[len - 1] == '\n') {
            instruction[len - 1] = '\0';  // Remove newline character
        }

        // this is here since the done input counts as an instruction
        // so we use this to skip it and keep the code running
        if (strlen(instruction) == 0) {
            printf("Empty instruction on line %d\n", lineNumber);
            continue;  // Skip empty instructions
        }

        // lets the user see in the terminal the current instruction they have typed
        printf("Instruction %d: %s\n", lineNumber, instruction);  
        
        // sends the instructions and linenumber to a verification function
        validateAndTranslateInstruction(instruction, lineNumber);  // Validate and translate the instruction
    }

    fclose(file);
}


// Validates the opcode and translates the instruction to LEGv8 assembly
void validateAndTranslateInstruction(const char *instruction, int lineNumber) {

    // Defined LEGv8 opcodes for instructions
    const char *add_op = "10001011000";
    const char *addi_op = "1001000100";
    const char *sub_op = "11001011000";
    const char *subi_op = "1101000100";
    const char *ldur_op = "11111000010";
    const char *stur_op = "11111000000";

    // will hold the extracted values
    // always 1 above the needed amount to account for blankspace
    char opcode[12];
    char rest[23];

    // seperates the opcode if the opcode matches the 10 bit instructions
    if(strncmp(instruction, addi_op, 10) == 0 || strncmp(instruction, subi_op, 10) == 0) {
        strncpy(opcode, instruction, 10);
        opcode[10] = '\0';
        strncpy(rest, instruction + 10, 22);
        rest[22] = '\0';

    } else {
        // seperates the opcode for the 11 bit instructions
        strncpy(opcode, instruction, 11);
        opcode[11] = '\0';
        strncpy(rest, instruction + 11, 21);
        rest[21] = '\0';
    }
    
    //everything else is stored in the rest variable 

    // Debugging tool 
    printf("Extracted Opcode: \"%s\"\n", opcode);
    printf("Extracted Rest: \"%s\"\n", rest);
    
    
    // Match opcode to known LEGv8 instructions and call translation functions
    if (strcmp(opcode, add_op) == 0) {
        translateRFormat(rest, "ADD");
    } else if (strcmp(opcode, addi_op) == 0) {
        translateIFormat(rest, "ADDI");
    } else if (strcmp(opcode, sub_op) == 0) {
        translateRFormat(rest, "SUB");
    } else if (strcmp(opcode, subi_op) == 0) {
        translateIFormat(rest, "SUBI");
    } else if (strcmp(opcode, ldur_op) == 0) {
        translateDFormat(rest, "LDUR");
    } else if (strcmp(opcode, stur_op) == 0) {
        translateDFormat(rest, "STUR");
    } else {
        // Print error if opcode doesn't match any of the above
        printError("Unknown opcode", lineNumber);  
    }
}


// Translates R-format instructions (ADD and SUB)
void translateRFormat(const char *rest, const char *operation) {
    // these variables to hold the seperated bits for translation
    char secondReg[6], shiftAmount[7], firstReg[6], destReg[6];

    // seperates the rest of the bits into their respective positions
    strncpy(secondReg, rest, 5);
    secondReg[5] = '\0';
    strncpy(shiftAmount, rest + 5, 6);
    shiftAmount[6] = '\0';
    strncpy(firstReg, rest + 11, 5);
    firstReg[5] = '\0';
    strncpy(destReg, rest + 16, 5);
    destReg[5] = '\0';

    // takes the registers and converts them from binary to decimal 
    int secondRegDec = binaryToDecimal(secondReg);
    int firstRegDec = binaryToDecimal(firstReg);
    int destRegDec = binaryToDecimal(destReg);

    // outputs the converted opcode into proper LegV8 format
    printf("%s X%d, X%d, X%d\n\n", operation, destRegDec, firstRegDec, secondRegDec);
}

// Translates I-format instructions (ADDI and SUBI)
void translateIFormat(const char *rest, const char *operation) {
    // these variables to hold the seperated bits for translation
    char immediate[13], sourceReg[6], destReg[6];

    // seperates the rest of the bits into their respective positions
    strncpy(immediate, rest, 12);
    immediate[12] = '\0';
    strncpy(sourceReg, rest + 12, 5);
    sourceReg[5] = '\0';
    strncpy(destReg, rest + 17, 5);
    destReg[5] = '\0';

    // takes the registers and converts them from binary to decimal 
    int immediateDec = binaryToDecimal(immediate);
    int sourceRegDec = binaryToDecimal(sourceReg);
    int destRegDec = binaryToDecimal(destReg);


    // outputs the converted opcode into proper LegV8 format
    printf("%s X%d, X%d, #%d\n\n", operation, destRegDec, sourceRegDec, immediateDec);
}

// Translates D-format instructions (LDUR and STUR)
void translateDFormat(const char *rest, const char *operation) {
    // these variables to hold the seperated bits for translation
    char address[10], op2[3], sourceReg[6], destReg[6];
    
    // seperates the rest of the bits into their respective positions
    strncpy(address, rest, 9);
    address[9] = '\0';
    strncpy(op2, rest + 9, 2);
    op2[2] = '\0';
    strncpy(sourceReg, rest + 11, 5);
    sourceReg[5] = '\0';
    strncpy(destReg, rest + 16, 5);
    destReg[5] = '\0';

    // takes the registers and converts them from binary to decimal 
    int addressDec = binaryToDecimal(address);
    int sourceDec = binaryToDecimal(sourceReg);
    int destDec = binaryToDecimal(destReg);
    
    // outputs the converted opcode into proper LegV8 format
    printf("%s X%d, [X%d, #%d]\n\n", operation, destDec, sourceDec, addressDec);
}

// takes a binary string and converts it to decimal format
int binaryToDecimal(const char *bin) {
    int decimal = 0, i = 0;
    int len = strlen(bin);
    for (i = 0; i < len; i++) {
        decimal = decimal * 2 + (bin[i] - '0');
    }
    return decimal;
}


// Prints an error message and exits the program
void printError(const char *message, int lineNumber) {
    fprintf(stderr, "Error on line %d: %s\n", lineNumber, message);
    exit(EXIT_FAILURE);
}