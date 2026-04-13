///**
////*************************************************************************
//// Name of Group Members: Brandon Mayer, Renato Febbi
//// Creation Date:4/2/2026
//// Lab Section:  61
//// Lab this program is associated with: Project 1
//// Lab due date: 4/12/2026
////
//// Purpose of this Program: Multi-purpose Theater Control System
//// Hardware Inputs used: SW1, SW2, IR Sensor
////
//// Hardware Outputs used: 4 LED ouptuts
////
//// Additional files needed: inc folder, driverlib folder
////
//// Date of last modification: 4/11/26
////
////*************************************************************************


#include <stdbool.h>
#include <stdint.h>
#include "inc/tm4c123gh6pm.h"
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/sysctl.h"
#include "driverlib/interrupt.h"
#include "driverlib/gpio.h"
#include "driverlib/timer.h"
#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"

#define Off 0
#define House 1
#define Music0 2
#define Music1 3
#define Music_House 4
#define Music_Speaker 5
#define Speaker0 6
#define Speaker1 7
#define Speaker_Music 8
#define Speaker_House 9

struct state {
    unsigned char out;       // The output for H, V (PC6 & PC5), S;         (PC7, PC6, PC5, PC4)
    //House LED PC4     0001 0000 0x10
    //Visual LED1 PC5   0010 0000 0x20
    //Visual LED2 PC6   0100 0000 0x40
    //Spotlight LED PC7 1000 0000 0x80

    unsigned long wait;      //Time delay
    unsigned char next[8];
    //**IR SENSOR NOT ACTIVE
    // 000 Both switches pressed (0)
    // 001 Left switch pressed   (1)
    // 010 Right switch pressed  (2)
    // 011 No switch pressed     (3)

    //**IR SENSOR ACTIVE
    // 100 Both switches pressed (4)
    // 101 Left switch pressed   (5)
    // 110 Right switch pressed  (6)
    // 111 No switch pressed     (7)
};

typedef const struct state stype;
stype fsm[10] = {
                 //Out, Time, Both, Left, Right, None (No IR), Both, Left, Right, None (With IR)
                 {0x00, 1000, {House, Off, Off, Off, House, Off, Off, Off}},// Off                                                     H=0, V=00, S=0
                 {0x10, 1000, {Off, Speaker0, Music0, House, Off, Speaker0, Music0, House}}, //House                                   H=1, V=00, S=0
                 {0x20, 500, {Music_House, Music_Speaker, House, Music1, Music_House, Music_Speaker, House, Music1}},//Music0          H=0, V=01, S=0
                 {0x40, 500, {Music_House, Music_Speaker, House, Music0, Music_House, Music_Speaker, House, Music0}},//Music1          H=0, V=10, S=0
                 {0x10, 1000, {Off, Off, Off, Off, Off, Off, Off, Off}},//Music_House                                                  H=1, V=00, S=0
                 {0x10, 1000, {Speaker0, Speaker0, Speaker0, Speaker0, Speaker0, Speaker0, Speaker0, Speaker0}},//Music_Speaker        H=1, V=00, S=0
                 //The buttons take importance over the IR sensor so if buttons are pressed while IR sensor is active it prioritizes buttons
                 {0x00, 100, {Speaker_House, House, Speaker_Music, Speaker0, Speaker_House, House, Speaker_Music, Speaker1}},//Speaker0 H=0, V=00, S=0
                 {0x80, 100, {Speaker_House, House, Speaker_Music, Speaker0, Speaker_House, House, Speaker_Music, Speaker1}},//Speaker1 H=0, V=00, S=1
                 {0x10, 1000, {Music0, Music0, Music0, Music0, Music0, Music0, Music0, Music0}},//Speaker_Music                        H=1, V=00, S=0
                 {0x10, 1000, {Off, Off, Off, Off, Off, Off, Off, Off}},//Speaker_House                                                H=1, V=00, S=0

};

void portF_switch_setup(int pin);
void portC_led_setup(void);
unsigned char Get_Input(void);
void setWait(unsigned long time);
void button_control(void);
void portB_sensor_setup();


//Global button flags (Active low)
int RsFlag = 1;
int LsFlag = 1;



int main(void)
{
    unsigned char cstate = Off;
    unsigned char input;


    SysCtlClockSet(SYSCTL_SYSDIV_1 | SYSCTL_USE_OSC | SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);

    portF_switch_setup(0x11); // Setup SW1 (PF4) and SW2 (PF0)
    portC_led_setup();        // Setup LEDs
    portB_sensor_setup();   //Setup Sensors



    //CREATES AN INTURRUPT FOR SW1 and SW2
    GPIOIntTypeSet(GPIO_PORTF_BASE , (GPIO_PIN_0 | GPIO_PIN_4 ), GPIO_FALLING_EDGE); //Defining the triggering behavior for both SW1 and SW2
    GPIOIntRegister( GPIO_PORTF_BASE, button_control); //Handling the interrupt by calling duty_control

    GPIOIntEnable(GPIO_PORTF_BASE , GPIO_PIN_0); //Explicitly enables switch 2 pin
    GPIOIntEnable(GPIO_PORTF_BASE , GPIO_PIN_4); //Explicitly enables switch 1 pin

    IntMasterEnable(); //Enables interrupts




    while(1) {
        //Sets Leds to current state
        GPIO_PORTC_DATA_R = (GPIO_PORTC_DATA_R & ~0xF0) | fsm[cstate].out;
        setWait(fsm[cstate].wait);//Sets Wait time
        input = Get_Input(); //Gets the button flags
        cstate = fsm[cstate].next[input];
    }

    return 0;
}



void setWait(unsigned long time) {
    SysCtlDelay((SysCtlClockGet() / 3000) * time);//Sets the delay
}

unsigned char Get_Input(void) {//Turns the Flag into an index that controls next state
    unsigned char LS_val = LsFlag;
    unsigned char RS_val = RsFlag;
    unsigned char IR_val = !(GPIO_PORTB_DATA_R & GPIO_PIN_0);

    LsFlag = 1;
    RsFlag = 1;

    return (IR_val << 2) | (LS_val << 1) | RS_val; //Returns index for ns
}



//Function to setup the two inputs SW1 and SW2
void portF_switch_setup(int pin){
    SYSCTL_RCGCGPIO_R |= 0x20;
    //Including the commit and lock registers for future switch 2 support
    GPIO_PORTF_LOCK_R|=0x4C4F434B; //Unlocking the register for SW2
    GPIO_PORTF_CR_R|=0x01; //Configure the commit register for Port F Pin 0

    GPIO_PORTF_DIR_R &= ~(pin); // use & and ~ operator to set switch as input
    GPIO_PORTF_PUR_R |= pin; //Activate Pull up resistor
    GPIO_PORTF_DEN_R |= pin;//Activate Data enable
}

//Function to setup the 4 output LEDS
void portC_led_setup(){
    SYSCTL_RCGCGPIO_R |= 0x04;
    GPIO_PORTC_DIR_R |= 0xF0;
    GPIO_PORTC_DEN_R |= 0xF0;
    GPIO_PORTC_DATA_R &= ~0xF0;
}

void button_control(){
    IntMasterDisable(); // disables interrupts


    if (0 == (GPIO_PORTF_DATA_R& GPIO_PIN_4)){ //Check if Sw1 is pressed
        LsFlag = 0;
    }
    if (0 == (GPIO_PORTF_DATA_R& GPIO_PIN_0)){ //Check if Sw2 is pressed
        RsFlag = 0;
    }
    GPIOIntClear(GPIO_PORTF_BASE , GPIO_PIN_0); //Clears the interrupt flag 2
    GPIOIntClear(GPIO_PORTF_BASE , GPIO_PIN_4); //Clears the interrupt flag 1
    IntMasterEnable(); // enables interrupts
}



void portB_sensor_setup() {
    SYSCTL_RCGCGPIO_R |= 0x02;            // Enable Port B clock
    while((SYSCTL_PRGPIO_R & 0x02) == 0); // Wait for Port B to be ready
    GPIO_PORTB_DIR_R &= ~0x01;            // PB0 as input
    GPIO_PORTB_DEN_R |= 0x01;             // PB0 digital enable
}
