#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define HEADER_SIZE 32
#define FORMAT_ID "BRL1"
#define FORMAT_VERSION 1
#define MODE_6DOT 6

#define BRAILLE_NUMBER_PREFIX 0x3C
#define BRAILLE_CAPITAL_PREFIX 0x20

typedef struct {
    char format_id[4];
    uint16_t version;
    uint8_t mode;
    uint8_t reserved1;
    uint32_t char_count;
    uint32_t checksum;
    uint8_t reserved[16];
} BrailleHeader;

uint8_t get_braille_pattern(char c) {
    char lower = tolower(c);

    if (lower >= 'a' && lower <= 'z') {
        switch (lower) {
            case 'a': return 0x01;
            case 'b': return 0x03;
            case 'c': return 0x09;
            case 'd': return 0x19;
            case 'e': return 0x11;
            case 'f': return 0x0B;
            case 'g': return 0x1B;
            case 'h': return 0x13;
            case 'i': return 0x0A;
            case 'j': return 0x1A;
            case 'k': return 0x05;
            case 'l': return 0x07;
            case 'm': return 0x0D;
            case 'n': return 0x1D;
            case 'o': return 0x15;
            case 'p': return 0x0F;
            case 'q': return 0x1F;
            case 'r': return 0x17;
            case 's': return 0x0E;
            case 't': return 0x1E;
            case 'u': return 0x25;
            case 'v': return 0x27;
            case 'w': return 0x3A;
            case 'x': return 0x2D;
            case 'y': return 0x3D;
            case 'z': return 0x35;
        }
    }

    if (c >= '0' && c <= '9') {
        switch (c) {
            case '0': return 0x1A;
            case '1': return 0x01;
            case '2': return 0x03;
            case '3': return 0x09;
            case '4': return 0x19;
            case '5': return 0x11;
            case '6': return 0x0B;
            case '7': return 0x1B;
            case '8': return 0x13;
            case '9': return 0x0A;
        }
    }

    switch (c) {
        case ' ': return 0x00;
        case ',': return 0x02;
        case '.': return 0x28;
        case '!': return 0x16;
        case '?': return 0x26;
        case '-': return 0x24;
        case '\'': return 0x04;
        case ';': return 0x06;
        case ':': return 0x12;
        case '"': return 0x10;
        case '(': return 0x16;
        case ')': return 0x34;
        case '/': return 0x0C;
        default: return 0x00;
    }
}

uint8_t get_braille_pattern_utf8(const unsigned char *str, int *bytes_consumed) {
    *bytes_consumed = 1;

    if (str[0] == 0xC3) {
        *bytes_consumed = 2;
        switch (str[1]) {
            // á ä é í ó ô ú ý
            case 0xA1:
            case 0x81: return 0x08;
            case 0xA4:
            case 0x84: return 0x03;
            case 0xA9:
            case 0x89: return 0x1C;
            case 0xAD:
            case 0x8D: return 0x0C;
            case 0xB3:
            case 0x93: return 0x2A;
            case 0xB4:
            case 0x94: return 0x3E;
            case 0xBA:
            case 0x9A: return 0x2C;
            case 0xBD:
            case 0x9D: return 0x2E;
        }
    } else if (str[0] == 0xC4) {
        *bytes_consumed = 2;
        switch (str[1]) {
            // č ď ľ ĺ
            case 0x8D:
            case 0x8C: return 0x29;
            case 0x8F:
            case 0x8E: return 0x39;
            case 0xBA:
            case 0xB9: return 0x28;
            case 0xBE:
            case 0xBD: return 0x38;
        }
    } else if (str[0] == 0xC5) {
        *bytes_consumed = 2;
        switch (str[1]) {
            //  ň ŕ ř š ť ž
            case 0x88:
            case 0x87: return 0x2B;
            case 0x95:
            case 0x94: return 0x37;
            case 0x99:
            case 0x98: return 0x17;
            case 0xA1:
            case 0xA0: return 0x31;
            case 0xA5:
            case 0xA4: return 0x33;
            case 0xBE:
            case 0xBD: return 0x2E;
        }
    }

    *bytes_consumed = 1;
    return get_braille_pattern(str[0]);
}

uint32_t calculate_checksum(const uint8_t *data, uint32_t size) {
    uint32_t sum = 0;
    for (uint32_t i = 0; i < size; i++) {
        sum += data[i];
    }
    return sum;
}

uint32_t text_to_braille(const char *text, uint8_t **braille_data) {
    uint32_t text_len = strlen(text);
    uint8_t *temp = malloc(text_len * 2);

    if (temp == NULL) {
        return 0;
    }

    uint32_t count = 0;
    uint32_t i = 0;
    int number_mode = 0;

    while (i < text_len) {
        int bytes_consumed;
        unsigned char c = (unsigned char) text[i];

        if (isdigit(c)) {
            if (!number_mode) {
                temp[count++] = BRAILLE_NUMBER_PREFIX;
                number_mode = 1;
            }
        } else {
            number_mode = 0;
        }

        if (isupper(c)) {
            temp[count++] = BRAILLE_CAPITAL_PREFIX;
        }

        temp[count++] = get_braille_pattern_utf8((const unsigned char *) &text[i], &bytes_consumed);

        i += bytes_consumed;
    }

    *braille_data = realloc(temp, count);
    if (*braille_data == NULL) {
        free(temp);
        return 0;
    }

    return count;
}

int write_braille_file(const char *filename, const uint8_t *data, uint32_t count) {
    FILE *file = fopen(filename, "wb");
    if (file == NULL) {
        printf("can't make File \n");
        return 0;
    }

    BrailleHeader header;
    memset(&header, 0, sizeof(BrailleHeader));

    memcpy(header.format_id, FORMAT_ID, 4);
    header.version = FORMAT_VERSION;
    header.mode = MODE_6DOT;
    header.char_count = count;
    header.checksum = calculate_checksum(data, count);

    fwrite(&header, sizeof(BrailleHeader), 1, file);
    fwrite(data, 1, count, file);

    fclose(file);
    return 1;
}

int read_braille_file(const char *filename, BrailleHeader *header, uint8_t **data) {
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        printf("can't open file\n");
        return 0;
    }

    size_t read = fread(header, sizeof(BrailleHeader), 1, file);
    if (read != 1) {
        printf("can't read header\n");
        fclose(file);
        return 0;
    }

    if (memcmp(header->format_id, FORMAT_ID, 4) != 0) {
        printf("wrongg file format\n");
        fclose(file);
        return 0;
    }

    *data = malloc(header->char_count);
    if (*data == NULL) {
        printf("no memory\n");
        fclose(file);
        return 0;
    }

    read = fread(*data, 1, header->char_count, file);
    if (read != header->char_count) {
        printf("can't read file\n");
        free(*data);
        fclose(file);
        return 0;
    }

    uint32_t computed_checksum = calculate_checksum(*data, header->char_count);
    if (computed_checksum != header->checksum) {
        printf("wrong checksum\n");
        free(*data);
        fclose(file);
        return 0;
    }

    fclose(file);
    return 1;
}

void print_braille_cell(uint8_t pattern, int row) {
    if (row == 0) {
        printf("%c%c ", (pattern & 0x01) ? 'O' : '.', (pattern & 0x08) ? 'O' : '.');
    } else if (row == 1) {
        printf("%c%c ", (pattern & 0x02) ? 'O' : '.', (pattern & 0x10) ? 'O' : '.');
    } else if (row == 2) {
        printf("%c%c ", (pattern & 0x04) ? 'O' : '.', (pattern & 0x20) ? 'O' : '.');
    }
}

void print_braille_text(const uint8_t *data, uint32_t count) {
    for (int row = 0; row < 3; row++) {
        for (uint32_t i = 0; i < count; i++) {
            print_braille_cell(data[i], row);
        }
        printf("\n");
    }
}

uint32_t count_relief_dots(const uint8_t *data, uint32_t count) {
    uint32_t total = 0;
    for (uint32_t i = 0; i < count; i++) {
        uint8_t pattern = data[i];
        for (int bit = 0; bit < 8; bit++) {
            if (pattern & 1 << bit) {
                total++;
            }
        }
    }
    return total;
}

void show_usage(const char *program_name) {
    printf("Usage:\n");
    printf("  %s -t <input.txt> <output.brl>  cconvert text file\n", program_name);
    printf("  %s -p <input.brl>               Print braille file\n", program_name);
}

void process_text_file(const char *input_file, const char *output_file) {
    FILE *file = fopen(input_file, "r");
    if (file == NULL) {
        printf("cant open file\n");
        return;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char *text = malloc(file_size + 1);
    if (text == NULL) {
        printf("error with memory\n");
        fclose(file);
        return;
    }

    size_t read = fread(text, 1, file_size, file);
    text[read] = '\0';
    fclose(file);

    uint8_t *braille_data;
    uint32_t count = text_to_braille(text, &braille_data);

    if (count == 0) {
        printf("no convert");
        free(text);
        return;
    }

    if (write_braille_file(output_file, braille_data, count)) {
        printf("converted %u characters to Braille\n", count);
        printf("in file: %s\n", output_file);
    }

    free(text);
    free(braille_data);
}


void process_braille_file(const char *input_file) {
    BrailleHeader header;
    uint8_t *data;

    if (!read_braille_file(input_file, &header, &data)) {
        return;
    }

    printf("braille file %s\n", input_file);
    printf("format %c%c%c%c, version %u, mode %u-dot\n",
           header.format_id[0], header.format_id[1],
           header.format_id[2], header.format_id[3],
           header.version, header.mode);
    printf("\n");

    print_braille_text(data, header.char_count);

    uint32_t dots = count_relief_dots(data, header.char_count);
    printf("\npocet znakov: %u, pocet reliefnych bodov %u\n",
           header.char_count, dots);

    free(data);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        show_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "-t") == 0) {
        if (argc != 4) {
            show_usage(argv[0]);
            return 1;
        }
        process_text_file(argv[2], argv[3]);
    } else if (strcmp(argv[1], "-p") == 0) {
        process_braille_file(argv[2]);
    } else {
        printf("wrongg options '%s'\n\n", argv[1]);
        show_usage(argv[0]);
        return 1;
    }

    return 0;
}
