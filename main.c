//Electronic Access Control & Security Monitoring System
#include <stm32c0xx_hal.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdbool.h>

//PINS DEFINITION
// GREEN LED  - PB3 - ACCESS GRANTED
// RED LED    - PB4 - ACCESS DENIED (ALARM ENABLED)
// YELLOW LED - PB5 - ARMED (READY)
// BUZZER     - PB6 - ALARM

// USART2 TX  - PA2
// USART2 RX  - PA3
//------------------

//GLOBAL CONSTS AND VARIABLES
UART_HandleTypeDef huart2;

//uart stuff
char RxByte;
char word[50]={0};
char *p=word;

//flags
volatile bool CmdReady=false;

bool alarmTimeStart=false; //autoedgetrigger
bool alarmON=false; // just to keep alarm on even at ADMIN
uint32_t alarmFreqTimer;

bool GRANTEDtimeStart=false; //autoedgetrigger
uint32_t GRANTEDstartTimer;

bool passwordReady=false;
bool adminKeyReady=false;
bool changePASSRdy=false;
bool changeKEYRdy=false;

int LEDnum1=5; //default
bool enableLED=false;
bool enableLEDstart=false; //edgetrigger
uint32_t LEDstartTimer;

bool startTimerTick=false; // for alarm start condition
uint32_t startTimer; // also for alarm start time

//passwords
char ADMIN_KEY[20]="admin123";
char DOOR_PASSWORD[20]="1234";
int ATTEMPTS_LEFT=3;
int ADMIN_ATTEMPTS=3;

//statemachine
enum MachineState{
    LOCKED,
    GRANTED,
    ALARM,
    ADMIN
};

enum MachineState currState=LOCKED;

//log history
typedef struct LOG{
    int SlNo;
    uint32_t timeStamp;
    char Action[20];
}LogHist;

int logshowindex;
#define LOGSIZE 30  //to prevent variable array size error
LogHist log1[LOGSIZE]={0};
int LogIndex=0;
int LogIndexScrollStack=0;

//---------------------------

//FUNCTIONS
void SysTick_Handler(void){
    HAL_IncTick();
}

bool PasswordChecker(char password[]){
    if(strcmp(password,DOOR_PASSWORD)==0){
        return true;
    }
    else{
        return false;
    }
}

bool AdminChecker(char KEY[]){
    if(strcmp(KEY,ADMIN_KEY)==0){
        return true;
    }
    else{
        return false;
    }
}

void GPIO_Init(void){
    GPIO_InitTypeDef config={0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    config.Pin=GPIO_PIN_3 |GPIO_PIN_4 |GPIO_PIN_5 |GPIO_PIN_6 ;
    config.Mode=GPIO_MODE_OUTPUT_PP;
    config.Pull=GPIO_NOPULL;
    config.Speed=GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOB,&config);

    config.Pin=GPIO_PIN_2 |GPIO_PIN_3;
    config.Mode=GPIO_MODE_AF_PP;
    config.Alternate=GPIO_AF1_USART2;

    HAL_GPIO_Init(GPIOA,&config);
}

void UART_Init(void){
    __HAL_RCC_USART2_CLK_ENABLE();

    huart2.Instance=USART2;
    huart2.Init.BaudRate=115200;
    huart2.Init.WordLength=UART_WORDLENGTH_8B;
    huart2.Init.Parity=UART_PARITY_NONE;
    huart2.Init.StopBits=UART_STOPBITS_1;
    huart2.Init.Mode=UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl=UART_HWCONTROL_NONE;
    huart2.Init.OverSampling=UART_OVERSAMPLING_16;

    HAL_UART_Init(&huart2);

    HAL_NVIC_SetPriority(USART2_IRQn,0,0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
}

void StateXLED(int LEDnum,char startORstop[]){
    if(LEDnum==3 && strcmp(startORstop,"ON")==0){
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_3,GPIO_PIN_SET);
    }
    else if(LEDnum==4 && strcmp(startORstop,"ON")==0){
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_4,GPIO_PIN_SET);
    }
    else if(LEDnum==3 && strcmp(startORstop,"OFF")==0){
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_3,GPIO_PIN_RESET);
    }
    else if(LEDnum==4 && strcmp(startORstop,"OFF")==0){
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_4,GPIO_PIN_RESET);
    }
}

static void uart_send_int(int num) {
    char num_buf[12];
    int i = 0;
    if (num == 0) {
        HAL_UART_Transmit(&huart2, (uint8_t *)"0", 1, HAL_MAX_DELAY);
        return;
    }
    if (num < 0) {
        HAL_UART_Transmit(&huart2, (uint8_t *)"-", 1, HAL_MAX_DELAY);
        num = -num;
    }
    while (num > 0) {
        num_buf[i++] = (num % 10) + '0';
        num /= 10;
    }
    while (i > 0) {
        HAL_UART_Transmit(&huart2, (uint8_t *)&num_buf[--i], 1, HAL_MAX_DELAY);
    }
}

static void uart_send_uint(uint32_t num) {
    char num_buf[12];
    int i = 0;
    if (num == 0) {
        HAL_UART_Transmit(&huart2, (uint8_t *)"0", 1, HAL_MAX_DELAY);
        return;
    }
    while (num > 0) {
        num_buf[i++] = (num % 10) + '0';
        num /= 10;
    }
    while (i > 0) {
        HAL_UART_Transmit(&huart2, (uint8_t *)&num_buf[--i], 1, HAL_MAX_DELAY);
    }
}


void SndMsg(const char *format, ...) {
    va_list args;
    va_start(args, format);

    for (const char *ptr = format; *ptr != '\0'; ptr++) {
        if (*ptr == '%' && *(ptr + 1) != '\0') {
            ptr++;
            if (*ptr == 'd') {
                uart_send_int(va_arg(args, int));
            } 
            else if (*ptr == 'u') {
                uart_send_uint(va_arg(args, uint32_t));
            }
            else if (*ptr == 's') {
                char *s = va_arg(args, char *);
                HAL_UART_Transmit(&huart2, (uint8_t *)s, strlen(s), HAL_MAX_DELAY);
            }
        } else {
            HAL_UART_Transmit(&huart2, (uint8_t *)ptr, 1, HAL_MAX_DELAY);
        }
    }
    va_end(args);
}

void AddLog(const char actionstr[]){
    if(LogIndex>=LOGSIZE){
        LogIndex=0;
        LogIndexScrollStack+=LOGSIZE;
    }
    log1[LogIndex].SlNo=LogIndexScrollStack+LogIndex+1;
    log1[LogIndex].timeStamp=HAL_GetTick();
    strncpy(log1[LogIndex].Action,actionstr,sizeof(log1[LogIndex].Action)-1);
    log1[LogIndex].Action[sizeof(log1[LogIndex].Action)-1]='\0';
    LogIndex++;
}

void executeCmd(char command[]){
    if(strcmp(command,"HELP")==0){
        SndMsg("HELP - Display available commands\r\n");
        SndMsg("ACCESS - To enter password of door\r\n");
        SndMsg("ADMIN - To enter admin mode\r\n\n");
        SndMsg("ADMIN ONLY COMMANDS BELOW\r\n");
        SndMsg("STATUS - To check door status\r\n");
        SndMsg("LOG - To check entry log\r\n");
        SndMsg("CLEARLOG - To clear entry log\r\n");
        SndMsg("CHANGEPASS - To change the door password\r\n");
        SndMsg("CHANGEKEY - To change admin key\r\n");
        SndMsg("RESET - Turn off ringing alarm\r\n");
        SndMsg("UPTIME - Display uptime of system\r\n");
        SndMsg("EXIT - To exit admin mode\r\n\n");
    }

    //PASSWORD ASK
    else if(strcmp(command,"ACCESS")==0 && passwordReady==false && currState!=ALARM){
        SndMsg("Enter Password: (Attempts left: %d)\r\n",ATTEMPTS_LEFT);
        passwordReady=true;
    }
    else if(passwordReady){// PASSWORD GRANTED
        if(PasswordChecker(command)){
            currState=GRANTED;
            passwordReady=false;
            enableLED=true;
            ATTEMPTS_LEFT=3;
            LEDnum1=3;
            AddLog("ACCESS GRANTED");//LOG THIS EVENT
            SndMsg("\r\nACCESS GRANTED!\r\nEnter Command:\r\n");
            
        }
        else{ // PASSWORD DENIED
            if(ATTEMPTS_LEFT>1){
                ATTEMPTS_LEFT--;
                SndMsg("\r\nDENIED\r\nEnter Command:\r\n");
                enableLED=true;
                passwordReady=false;
                LEDnum1=4;
            }
            else{
                currState=ALARM;
                alarmON=true; //alarm trigger
                passwordReady=false;
                HAL_GPIO_WritePin(GPIOB,GPIO_PIN_4,GPIO_PIN_SET);
                SndMsg("\r\nALARM TRIGGERED!\r\nEnter Command:\r\n");
            }
            AddLog("ACCESS DENIED");//LOG THIS EVENT
        }
    }

    //ADMIN ASK
    else if(strcmp(command,"ADMIN")==0 && adminKeyReady==false){
        SndMsg("Enter Password: (Attempts left: %d)\r\n",ADMIN_ATTEMPTS);
        adminKeyReady=true;
    }
    else if(adminKeyReady){
        if(AdminChecker(command)){ //ADMIN GRANTED
            currState=ADMIN;
            adminKeyReady=false;
            enableLED=true;
            ADMIN_ATTEMPTS=3;
            LEDnum1=3;
            SndMsg("\r\nENTERED ADMIN MODE\r\nEnter Command:\r\n");
            AddLog("ENTERED ADMIN");//LOG THIS EVENT 
        }
        else{ // ADMIN FAILED
            if(ADMIN_ATTEMPTS>1){
                ADMIN_ATTEMPTS--;
                SndMsg("\r\nDENIED\r\nEnter Command:\r\n");
                enableLED=true;
                adminKeyReady=false;
                LEDnum1=4;
            }
            else{
                if(currState!=ALARM){
                    currState=ALARM;
                    alarmON=true;
                    adminKeyReady=false;
                    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_4,GPIO_PIN_SET);
                    SndMsg("\r\nALARM TRIGGERED! Enter Command:\r\n");
                }
                ADMIN_ATTEMPTS=3;
            }
            AddLog("ADMIN DENIED");//LOG THIS EVENT
            }
    }

    else if(strcmp(command,"RESET")==0 && currState==ADMIN){ // RESETING ALARM
        alarmON=false;
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_5,GPIO_PIN_SET); //set yellow
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_4,GPIO_PIN_RESET); // off red
        SndMsg("\r\nSUCCESSFULLY RESET ALARM\r\nEnter Command:\r\n");
        AddLog("ALARM RESET");
    }

    else if(strcmp(command,"STATUS")==0 && currState==ADMIN){ // STATUS ADMIN
        SndMsg("\r\n-----STATUS-----\r\n");
        if(alarmON){
            SndMsg("ALARM: ACTIVE\r\n");
        }
        else{
            SndMsg("ALARM: INACTIVE\r\n");
        }
        SndMsg("UPTIME: %u ms\r\n",HAL_GetTick());
        SndMsg("FAILED ATTEMPTS: %d/3\r\n",(3-ATTEMPTS_LEFT));
        // PUT LOG ENTRIES NUMBER HERE LATER
        SndMsg("ADMIN MODE: YES\r\n");
        SndMsg("----------------\r\n\r\nEnter Command:\r\n");
    }

    else if(strcmp(command,"LOG")==0 && currState==ADMIN){ // SHOW LOG ADMIN
        SndMsg("\r\n-----LOG-----\r\n");
        int count=(LogIndexScrollStack==0)? LogIndex:LOGSIZE;
        int start=(count==LOGSIZE)? LogIndex:0;

        for(int i=0; i<count; i++){
            int index = (start+i)%LOGSIZE;

            SndMsg("%d | Time: %u ms | Action: %s\r\n",
                log1[index].SlNo,
                log1[index].timeStamp,
                log1[index].Action);
                }
        SndMsg("-------------\r\nEnter Command\r\n");
    }

    else if(strcmp(command,"CLEARLOG")==0 && currState==ADMIN){ // CLEAR LOG
        memset(log1,0,sizeof(log1));
        LogIndex=0;
        LogIndexScrollStack=0;
        SndMsg("\r\nCLEARED LOG\r\nEnter Command:\r\n");
    }

    else if(strcmp(command,"CHANGEPASS")==0 && currState==ADMIN && changePASSRdy==false){ // CHANGE PASSWORD ASK
        changePASSRdy=true;
        SndMsg("\r\nENTER NEW PASSWORD:\r\n");
    }
    else if(changePASSRdy){ //CHANGE PASS
        strncpy(DOOR_PASSWORD,command,sizeof(DOOR_PASSWORD)-1);
        DOOR_PASSWORD[sizeof(DOOR_PASSWORD)-1]='\0';
        SndMsg("\r\nPASSWORD CHANGED\r\nEnter Command:\r\n");
        AddLog("PASS CHANGED");
        changePASSRdy=false;
    }

    else if(strcmp(command,"CHANGEKEY")==0 && currState==ADMIN && changeKEYRdy==false){ // CHANGE ADMIN KEY ASK
        changeKEYRdy=true;
        SndMsg("\r\nENTER NEW ADMIN KEY:\r\n");
    }
    else if(changeKEYRdy){ //CHANGE KEY
        strncpy(ADMIN_KEY,command,sizeof(ADMIN_KEY)-1);
        ADMIN_KEY[sizeof(ADMIN_KEY)-1]='\0';
        SndMsg("\r\nADMIN KEY CHANGED\r\nEnter Command:\r\n");
        AddLog("KEY CHANGED");
        changeKEYRdy=false;
    }

    else if(strcmp(command,"EXIT")==0 && currState==ADMIN){ // EXITING ADMIN
        currState=LOCKED;
        SndMsg("\r\nEXITED ADMIN MODE\r\nEnter Command:\r\n");
        AddLog("EXITED ADMIN");
    }


    else{
        SndMsg("Invalid Command. Please try again.\r\n");
    }
}

void USART2_IRQHandler(void){
    HAL_UART_IRQHandler(&huart2);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
    if(huart->Instance==USART2){
        if(RxByte=='\r' || RxByte=='\n'){
            CmdReady=true;
        }
        else if(RxByte=='\b' || RxByte==127){
            if(p>word){
                p--;
                *p='\0';
                SndMsg("\b \b");
            }
        }
        else{
            if(p<(word+sizeof(word)-1)){
                *p=RxByte;
                p++;
                HAL_UART_Transmit_IT(&huart2,(uint8_t*)&RxByte,1);
            }
        }
    }
    HAL_UART_Receive_IT(&huart2,(uint8_t*)&RxByte,1);
}

//---------------------------



//MAIN
int main(void){
    HAL_Init();
    GPIO_Init();
    UART_Init();

    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_5,GPIO_PIN_SET); //initially armed
    SndMsg("\nEnter Command: (Type HELP to show all commands)\r\n");
    HAL_UART_Receive_IT(&huart2,(uint8_t*)&RxByte,1);
    while(1){
        // FOR EXECUTION
        if(CmdReady){
            CmdReady=false;
            SndMsg("\r\n");
            executeCmd(word);
            memset(word,0,sizeof(word));
            p=word;
        }
        //----------------

        //FOR RED AND GREEN LED TIMING ON OFF
        if(enableLED==true && enableLEDstart==false){
            LEDstartTimer=HAL_GetTick();
            StateXLED(LEDnum1,"ON");
            enableLEDstart=true;
        }
        else if(enableLED==true && enableLEDstart==true && (HAL_GetTick()-LEDstartTimer)>=5000){
            StateXLED(LEDnum1,"OFF");
            enableLED=false;
            enableLEDstart=false;
        }
        //-------------------------

        //FOR AUTO RELOCKING
        if(currState==GRANTED && GRANTEDtimeStart==false){
            GRANTEDstartTimer=HAL_GetTick();
            HAL_GPIO_WritePin(GPIOB,GPIO_PIN_5,GPIO_PIN_RESET);
            GRANTEDtimeStart=true;
        }
        else if(currState==GRANTED && GRANTEDtimeStart==true && (HAL_GetTick()-GRANTEDstartTimer)>=10000){
            currState=LOCKED;
            GRANTEDtimeStart=false;
            HAL_GPIO_WritePin(GPIOB,GPIO_PIN_5,GPIO_PIN_SET); // armed again
        }
        //---------------

        // ALARM
        if(alarmON==true && alarmTimeStart==false){
            alarmFreqTimer=HAL_GetTick();
            alarmTimeStart=true;
        }
        else if(alarmON==true && alarmTimeStart==true && (HAL_GetTick()-alarmFreqTimer)>=1){
            HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_6);
            alarmFreqTimer=HAL_GetTick();
        }
        else if(alarmON==false && alarmTimeStart==true){
            alarmTimeStart=false;
        }
        //-----------

    }
}
//----------------------------