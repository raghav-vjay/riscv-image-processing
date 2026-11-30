#include "dtekv-lib.h"
#include "filters.h"
#include "image.h"

/*
export PATH=/opt/quartus-prime/25.1/quartus/bin:$PATH
export PATH=/opt/riscv-gcc/2026.08.27/bin:$PATH
export PATH=/opt/dtekv-tools/2024.07.25:$PATH
*/

#define CHANNELS 3

#define PNG_HEADER_ADDRESS 0x02000000

#define PNG_WIDTH_OFFSET 16
#define PNG_HEIGHT_OFFSET 20

#define INPUT_ADDRESS  0x02000100
#define OUTPUT_ADDRESS 0x03000000

#define MAX_IMAGE_SIZE (OUTPUT_ADDRESS - INPUT_ADDRESS) // 16.7MB

unsigned char *input_buffer = (unsigned char *)INPUT_ADDRESS;
unsigned char *output_buffer = (unsigned char *)OUTPUT_ADDRESS;


void handle_interrupt(unsigned cause)
{
    // Not using interrupts yet
}

void set_display(int display_number, char value)
{
    volatile int *display;
    display = (volatile int *)(0x04000050 + (16 * display_number));

    static const int display_values[37] = {
        // 0-9
        64, 121, 36, 48, 25, 18, 2, 120, 0, 16,

        // A-Z
         8,   3, 70, 33,  6, 14,  66,  9, 121, 97,
         9,  71, 43, 43, 64, 12, 24, 47, 18,  7,
        65,  99, 65,  9, 17, 36,

        // blank
        127
    };

    if (value >= '0' && value <= '9') {
        *display = display_values[value - '0'];
    }
    else if (value >= 'A' && value <= 'Z') {
        *display = display_values[10 + value - 'A'];
    }
    else {
        *display = display_values[36];
    }
}

// ======================================================== Code from Lab 3 ================================================================

void set_leds(int led_mask) {
  volatile int *leds;
  leds = (volatile int*) 0x04000000; // leds points to the bits controlling the LEDs

  led_mask = led_mask & 0x3FF; // masking 10 lsb
  *leds = led_mask;
  return;
}

int get_sw(void) {
  volatile int *sw; //created a pointer to the swithes
  sw = (volatile int*) 0x04000010; //adress to the switches

  int value = *sw; //read current swith value in sw
  value = value & 0x3FF; //keep only the 10 lsbits
  return value; //return the value as an integer
}

int get_btn(void) {
  volatile int *button; //created a pointer to the button
  button = (volatile int*) 0x040000d0; //adress to the button

  int value = *button; //read current button value in *button
  value = value & 0x1; //keep only the 1 bit
  return value; //return the value as an integer
}

// =========================================================================================================================================

void swap_buffers(unsigned char **input_buffer, unsigned char **output_buffer)
{
    unsigned char *temp = *input_buffer;

    *input_buffer = *output_buffer;
    *output_buffer = temp;
}

unsigned int read_png_header(const unsigned char *bytes)
{
    unsigned int value = 0;

    value |= (unsigned int)bytes[0] << 24;
    value |= (unsigned int)bytes[1] << 16;
    value |= (unsigned int)bytes[2] << 8;
    value |= (unsigned int)bytes[3];

    return value;
}

// ========================================================= Advanced Project Code ========================================================================

unsigned int cycles_low;
unsigned int cycles_high;
unsigned long long cycles;

unsigned int instructions_low;
unsigned int instructions_high;
unsigned long long instructions;

unsigned int memory_instructions_low;
unsigned int memory_instructions_high;
unsigned long long memory_instructions;

unsigned int i_cache_misses_low;
unsigned int i_cache_misses_high;
unsigned long long i_cache_misses;

unsigned int d_cache_misses_low;
unsigned int d_cache_misses_high;
unsigned long long d_cache_misses;

unsigned int i_cache_stalls_low;
unsigned int i_cache_stalls_high;
unsigned long long i_cache_stalls;

unsigned int d_cache_stalls_low;
unsigned int d_cache_stalls_high;
unsigned long long d_cache_stalls;

unsigned int data_hazard_stalls_low;
unsigned int data_hazard_stalls_high;
unsigned long long data_hazard_stalls;

unsigned int alu_stalls_low;
unsigned int alu_stalls_high;
unsigned long long alu_stalls;


void clear_counters(void)
{
    asm volatile("csrw mcycle, x0");
    asm volatile("csrw mcycleh, x0");

    asm volatile("csrw minstret, x0");
    asm volatile("csrw minstreth, x0");

    asm volatile("csrw mhpmcounter3, x0");
    asm volatile("csrw mhpmcounter3h, x0");

    asm volatile("csrw mhpmcounter4, x0");
    asm volatile("csrw mhpmcounter4h, x0");

    asm volatile("csrw mhpmcounter5, x0");
    asm volatile("csrw mhpmcounter5h, x0");

    asm volatile("csrw mhpmcounter6, x0");
    asm volatile("csrw mhpmcounter6h, x0");

    asm volatile("csrw mhpmcounter7, x0");
    asm volatile("csrw mhpmcounter7h, x0");

    asm volatile("csrw mhpmcounter8, x0");
    asm volatile("csrw mhpmcounter8h, x0");

    asm volatile("csrw mhpmcounter9, x0");
    asm volatile("csrw mhpmcounter9h, x0");
}


void print_dec_64(unsigned long long number)  // Help from AI was used
{
    static const unsigned long long decimal_places[20] = {
        10000000000000000000ULL,
        1000000000000000000ULL,
        100000000000000000ULL,
        10000000000000000ULL,
        1000000000000000ULL,
        100000000000000ULL,
        10000000000000ULL,
        1000000000000ULL,
        100000000000ULL,
        10000000000ULL,
        1000000000ULL,
        100000000ULL,
        10000000ULL,
        1000000ULL,
        100000ULL,
        10000ULL,
        1000ULL,
        100ULL,
        10ULL,
        1ULL
    };

    char text[21];
    int text_index = 0;
    int found_first_digit = 0;

    if (number == 0) {
        print("0");
        return;
    }

    for (int place = 0; place < 20; place++) {

        unsigned int digit = 0;

        while (number >= decimal_places[place]) {
            number -= decimal_places[place];
            digit++;
        }

        if (digit > 0 || found_first_digit) {
            text[text_index] = '0' + digit;
            text_index++;
            found_first_digit = 1;
        }
    }

    text[text_index] = '\0';

    print(text);
}


void read_counters(void)
{
    /* Read the lower and upper 32 bits */

    asm volatile("csrr %0, mcycle" : "=r"(cycles_low));
    asm volatile("csrr %0, mcycleh" : "=r"(cycles_high));

    asm volatile("csrr %0, minstret" : "=r"(instructions_low));
    asm volatile("csrr %0, minstreth" : "=r"(instructions_high));

    asm volatile("csrr %0, mhpmcounter3" : "=r"(memory_instructions_low));
    asm volatile("csrr %0, mhpmcounter3h" : "=r"(memory_instructions_high));

    asm volatile("csrr %0, mhpmcounter4" : "=r"(i_cache_misses_low));
    asm volatile("csrr %0, mhpmcounter4h" : "=r"(i_cache_misses_high));

    asm volatile("csrr %0, mhpmcounter5" : "=r"(d_cache_misses_low));
    asm volatile("csrr %0, mhpmcounter5h" : "=r"(d_cache_misses_high));

    asm volatile("csrr %0, mhpmcounter6" : "=r"(i_cache_stalls_low));
    asm volatile("csrr %0, mhpmcounter6h" : "=r"(i_cache_stalls_high));

    asm volatile("csrr %0, mhpmcounter7" : "=r"(d_cache_stalls_low));
    asm volatile("csrr %0, mhpmcounter7h" : "=r"(d_cache_stalls_high));

    asm volatile("csrr %0, mhpmcounter8" : "=r"(data_hazard_stalls_low));
    asm volatile("csrr %0, mhpmcounter8h" : "=r"(data_hazard_stalls_high));

    asm volatile("csrr %0, mhpmcounter9" : "=r"(alu_stalls_low));
    asm volatile("csrr %0, mhpmcounter9h" : "=r"(alu_stalls_high));


    /* Combine the two 32-bit halves */

    cycles =
        ((unsigned long long)cycles_high << 32) | cycles_low;

    instructions =
        ((unsigned long long)instructions_high << 32) | instructions_low;

    memory_instructions =
        ((unsigned long long)memory_instructions_high << 32) | memory_instructions_low;

    i_cache_misses =
        ((unsigned long long)i_cache_misses_high << 32) | i_cache_misses_low;

    d_cache_misses =
        ((unsigned long long)d_cache_misses_high << 32) | d_cache_misses_low;

    i_cache_stalls =
        ((unsigned long long)i_cache_stalls_high << 32) | i_cache_stalls_low;

    d_cache_stalls =
        ((unsigned long long)d_cache_stalls_high << 32) | d_cache_stalls_low;

    data_hazard_stalls =
        ((unsigned long long)data_hazard_stalls_high << 32) | data_hazard_stalls_low;

    alu_stalls =
        ((unsigned long long)alu_stalls_high << 32) | alu_stalls_low;


    /* Print results */

    print("\n=== PERFORMANCE COUNTERS ===\n");

    print("Cycles: ");
    print_dec_64(cycles);
    print("\n");

    print("Instructions: ");
    print_dec_64(instructions);
    print("\n");

    print("Memory instructions: ");
    print_dec_64(memory_instructions);
    print("\n");

    print("I-cache misses: ");
    print_dec_64(i_cache_misses);
    print("\n");

    print("D-cache misses: ");
    print_dec_64(d_cache_misses);
    print("\n");

    print("I-cache stalls: ");
    print_dec_64(i_cache_stalls);
    print("\n");

    print("D-cache stalls: ");
    print_dec_64(d_cache_stalls);
    print("\n");

    print("Data-hazard stalls: ");
    print_dec_64(data_hazard_stalls);
    print("\n");

    print("ALU stalls: ");
    print_dec_64(alu_stalls);
    print("\n");

    print("============================\n");
}

// ================================================================================================================================

int main(void)
{
    const unsigned char *png_header = (const unsigned char *)PNG_HEADER_ADDRESS;

    int width = read_png_header(&png_header[PNG_WIDTH_OFFSET]);
    int height = read_png_header(&png_header[PNG_HEIGHT_OFFSET]);

    int image_size = width * height * CHANNELS;

    if (image_size > MAX_IMAGE_SIZE)
    {
        print("IMAGE_TOO_LARGE\n");

        set_display(5, ' ');
        set_display(4, 'P');
        set_display(3, 'H');
        set_display(2, 'O');
        set_display(1, 'T');
        set_display(0, 'O');

        for (volatile int i = 0; i < 6000000; i++) { // Delay
        }

        set_display(5, ' ');
        set_display(4, ' ');
        set_display(3, ' ');
        set_display(2, 'T');
        set_display(1, 'O');
        set_display(0, 'O');

        for (volatile int i = 0; i < 6000000; i++) { // Delay
        }

        set_display(5, ' ');
        set_display(4, 'L');
        set_display(3, 'A');
        set_display(2, 'R');
        set_display(1, 'G');
        set_display(0, 'E');

        for (volatile int i = 0; i < 6000000; i++) { // Delay
        }

        while (1)
        {
        }
    }

    while(1)
    {
        int sw = get_sw();

        set_leds(sw);

        int blank = 1; // Should we clear the display?

        if (((sw >> 9) & 0x1) == 1) 
        {
            // End
            set_display(5, ' ');
            set_display(4, ' ');
            set_display(3, ' ');
            set_display(2, 'E');
            set_display(1, 'N');
            set_display(0, 'D');

            blank = 0;
        } else if (sw < 10) {
            // sw = 0-9
            for (int j = 1; j < 6; j++) set_display(j, ' ');

            set_display(0, '0' + sw);

            blank = 0;
        } else if (sw == 10 || sw == 11) {
            // sw = 10 or 11
            for (int j = 2; j < 6; j++) set_display(j, ' ');

            set_display(1, '1');
            set_display(0, '0' + (sw - 10));

            blank = 0;
        }

        if (blank == 1) {
            for (int i = 0; i < 6; i++) set_display(i, ' ');
        }
         
        // upload value
        if (get_btn() == 1) 
        {
            sw = get_sw();

            if (((sw >> 9) & 0x1) == 1) // End
            {   
                unsigned char *final_output = (unsigned char *)OUTPUT_ADDRESS;

                if (input_buffer != final_output) 
                {   
                    for (int i = 0; i < image_size; i++)
                    {
                        final_output[i] = input_buffer[i];
                    }
                }
        
                set_display(5, 'O');
                set_display(4, 'U');
                set_display(3, 'T');
                set_display(2, 'P');
                set_display(1, 'U');
                set_display(0, 'T');

                break;
            }
            
            set_display(5, 'B');
            set_display(4, 'U');
            set_display(3, 'S');
            set_display(2, 'Y');
            set_display(1, ' ');
            set_display(0, ' ');

            switch (sw) {  //input_buffer is a pointer
                case 0:
                    clear_counters();
                    gaussian_blur_3x3(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 1:
                    clear_counters();
                    sharpen_3x3(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 2:
                    clear_counters();
                    gray_emboss_3x3(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 3:
                    clear_counters();
                    sobel_3x3(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 4:
                    clear_counters();
                    gaussian_blur_5x5(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 5:
                    clear_counters();
                    sharpen_5x5(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 6:
                    clear_counters();
                    gray_emboss_5x5(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 7:
                    clear_counters();
                    sobel_5x5(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 8:
                    clear_counters();
                    negative(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 9:
                    clear_counters();
                    grayscale(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                case 10:
                    clear_counters();
                    threshold(&input_buffer, &output_buffer, width, height, CHANNELS, 127);
                    read_counters();
                    break;

                case 11:
                    clear_counters();
                    auto_contrast(&input_buffer, &output_buffer, width, height, CHANNELS);
                    read_counters();
                    break;

                default:
                    set_display(5, ' ');
                    set_display(4, ' ');
                    set_display(3, ' ');
                    set_display(2, 'N');
                    set_display(1, 'O');
                    set_display(0, 'T');

                    for (volatile int i = 0; i < 6000000; i++) { // Delay
                    } 

                    set_display(5, ' ');
                    set_display(4, 'V');
                    set_display(3, 'A');
                    set_display(2, 'L');
                    set_display(1, 'I');
                    set_display(0, 'D');

                    for (volatile int i = 0; i < 6000000; i++) { // Delay
                    } 

                    // to cancel the swap later
                    swap_buffers(&input_buffer, &output_buffer);
                    break;
            }

            swap_buffers(&input_buffer, &output_buffer);

            set_display(5, ' ');
            set_display(4, ' ');
            set_display(3, 'D');
            set_display(2, 'O');
            set_display(1, 'N');
            set_display(0, 'E');

            for (volatile int i = 0; i < 6000000; i++) { // Delay
            }
        }
    }
    
    print("\nOutput is ready\n");

    while (1)
    {
    }
}
