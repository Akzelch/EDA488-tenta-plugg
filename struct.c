typedef struct{
    volatile unsigned int CTRL;
    volatile unsigned char SR;
    volatile unsigned int :0;
    volatile unsigned int CNTL;
    volatile unsigned int CNTH;
    volatile unsigned int CMPLR;
    volatile unsigned int CMPHR;


}STK_struct;

#define STK ((STK_struct *) 0xE00F000)
