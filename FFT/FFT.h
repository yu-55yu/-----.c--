#include "arm_math.h"
#include "arm_const_structs.h"
#include "math.h"
#include <stdio.h>
#include "main.h"
#include "usart.h"


void FFT_Process(void);
void IFFT_Process(void);
void window(void);
void ADC_FFT_Get_Wave_Mes(uint32_t Row,float Fs,float *VPP,float *Freq,int correctNum);
void Find_BaseIndex(void);