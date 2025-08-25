#include "FFT.h"
int fputc(int ch,FILE *f)
{
    HAL_UART_Transmit(&huart3,(uint8_t *)&ch,1,HAL_MAX_DELAY);
    return ch;
}
int fgetc(FILE *f)
{
    uint8_t ch;
    HAL_UART_Receive( &huart3,(uint8_t*)&ch,1, HAL_MAX_DELAY );
    return ch;
}


extern uint16_t ADC_Buffer[1024];


/* 变量 */
uint8_t ifftFlag = 0; 
int BaseIdx = 0; // 基波下标

/* 输入和输出缓冲 */
#define FFT_LEN 1024
#define ADC_LEN 1024

float FFT_Output[FFT_LEN]; 
float FFT_Input[FFT_LEN*2]; 
float IFFT_Output[FFT_LEN];

uint8_t EnableWindow; // 是否加窗
float Window_OutputBuffer[ADC_LEN]; // 窗函数输出缓冲




void FFT_Process(void)
{
	/*
	arm_rfft_fast_instance_f32 S;
	arm_rfft_fast_init_f32(&S, FFT_LEN);
	
	ifftFlag = 0; 
	for(int i=0; i<FFT_LEN; i++)
	{
		FFT_Input[i] = ADC_Buffer[i]*Window_OutputBuffer[i];
	}
	arm_rfft_fast_f32(&S, FFT_Input, FFT_Output, ifftFlag);
	*/
	for(int i=0;i<1024;i++)
    {
      FFT_Input[i * 2] = ADC_Buffer[i] * Window_OutputBuffer[i];
      FFT_Input[i * 2 + 1] = 0;                    
    }
    arm_cfft_f32(&arm_cfft_sR_f32_len1024, FFT_Input, 0, 1);
   
}


void IFFT_Process(void)
{
	/*
	arm_rfft_fast_instance_f32 S;
	arm_rfft_fast_init_f32(&S, FFT_LEN);

    ifftFlag = 1;
	arm_rfft_fast_f32(&S, FFT_Output, IFFT_Output, ifftFlag);
	*/
    arm_cfft_f32(&arm_cfft_sR_f32_len1024, FFT_Input, 1, 1);

    // 提取实部作为 IFFT 输出
    for (int i = 0; i < FFT_LEN; i++) {
        IFFT_Output[i] = FFT_Input[2*i];  // 取实部
    }
}



void window(void)
{
    for (int i = 0; i < ADC_LEN; i++)
    {
        if (EnableWindow)
        {
            float tempCos = cosf(2.0f * PI * i / (ADC_LEN - 1)); 
            Window_OutputBuffer[i] = 0.5f * (1.0f - tempCos);    // Hanning
        }
        else
        {
            Window_OutputBuffer[i] = 1.0f;                       // 不加窗
        }
    }
}


/* 找到基波的下标*/
void Find_BaseIndex(void)
{
    BaseIdx = 0;
    float max_val = 0;
    for (int i = 2; i < FFT_LEN / 2; i++) { // 遍历 0 ~ Fs/2 部分
        if (FFT_Output[i] > max_val) {
            max_val = FFT_Output[i];
            BaseIdx = i; // 记录基波的索引
        }
    }
}

/*输入参数为FFT计算后的结果，输出矫正后的频率和幅度

Row				FFT结果中峰值的位置
Fs				采样频率
VPP[0]			矫正后的幅值
Freq[0]			矫正后的频率
correctNum		矫正的点数，一般取2即可，确保峰值左右的correctNum内没有其他信号
FFT_Output		FFT结果的幅值数组	
*/

void ADC_FFT_Get_Wave_Mes(uint32_t Row,float Fs,float *VPP,float *Freq,int correctNum)
{
    int i;
    float k=2.667;                                     
    float DatePower1=0,DatePower2=0,f;
    for(i=-correctNum;i<=correctNum;i++)     
      {
          DatePower1+=(Row+i)*FFT_Output[Row+i]*FFT_Output[Row+i];
          DatePower2+=FFT_Output[Row+i]*FFT_Output[Row+i];
      }
      f=DatePower1/DatePower2;
      Freq[0] = f*Fs/FFT_LEN;
      VPP[0] = 2.0f*sqrtf(k*DatePower2);
}
