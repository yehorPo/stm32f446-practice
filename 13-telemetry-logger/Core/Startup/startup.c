#include "stm32f4xx.h"
#include "bsp.h"

extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

int main(void);
void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void Unused_Handler(void);
void SVC_Handler(void) __attribute__((weak, alias ("Unused_Handler")));
void DebugMon_Handler(void) __attribute__((weak, alias ("Unused_Handler")));
void PendSV_Handler(void) __attribute__((weak, alias ("Unused_Handler")));
void SysTick_Handler(void) __attribute__((weak, alias ("Unused_Handler")));
void EXTI15_10_IRQHandler(void) __attribute__((weak, alias("Unused_Handler")));
void USART2_IRQHandler(void) __attribute__((weak, alias("Unused_Handler")));
void TIM2_IRQHandler(void) __attribute__((weak, alias("Unused_Handler")));


void Reset_Handler(void) {
	SystemInit(); // до копіювання та оновлення памʼяті бо вона ще не ініціалізована щоб з нею працювати

	uint32_t* ram_start = &_sdata;
	uint32_t* ram_end = &_edata;
	const uint32_t* src = &_sidata;

	for(uint32_t* dst = ram_start; dst < ram_end; dst++) {
		*dst = *src;
		src++;
	}

	uint32_t* bss_start = &_sbss;
	uint32_t* bss_end = &_ebss;

	for(uint32_t* dst = bss_start; dst < bss_end; dst++) {
		*dst = 0;
	}

	main();

	while(1) {

	}
}

const uint32_t __attribute__((section(".isr_vector"))) vector_table[113] = {
		(uint32_t)&_estack,
		(uint32_t)Reset_Handler,
		(uint32_t)NMI_Handler,
		(uint32_t)HardFault_Handler,
		(uint32_t)MemManage_Handler,
		(uint32_t)BusFault_Handler,
		(uint32_t)UsageFault_Handler,
		0,
		0,
		0,
		0,
		(uint32_t)SVC_Handler,
		(uint32_t)DebugMon_Handler,
		0,
		(uint32_t)PendSV_Handler,
		(uint32_t)SysTick_Handler,
		(uint32_t)Unused_Handler,	//  16  IRQ 0
		(uint32_t)Unused_Handler,	//  17  IRQ 1
		(uint32_t)Unused_Handler,	//  18  IRQ 2
		(uint32_t)Unused_Handler,	//  19  IRQ 3
		(uint32_t)Unused_Handler,	//  20  IRQ 4
		(uint32_t)Unused_Handler,	//  21  IRQ 5
		(uint32_t)Unused_Handler,	//  22  IRQ 6
		(uint32_t)Unused_Handler,	//  23  IRQ 7
		(uint32_t)Unused_Handler,	//  24  IRQ 8
		(uint32_t)Unused_Handler,	//  25  IRQ 9
		(uint32_t)Unused_Handler,	//  26  IRQ 10
		(uint32_t)Unused_Handler,	//  27  IRQ 11
		(uint32_t)Unused_Handler,	//  28  IRQ 12
		(uint32_t)Unused_Handler,	//  29  IRQ 13
		(uint32_t)Unused_Handler,	//  30  IRQ 14
		(uint32_t)Unused_Handler,	//  31  IRQ 15
		(uint32_t)Unused_Handler,	//  32  IRQ 16
		(uint32_t)Unused_Handler,	//  33  IRQ 17
		(uint32_t)Unused_Handler,	//  34  IRQ 18
		(uint32_t)Unused_Handler,	//  35  IRQ 19
		(uint32_t)Unused_Handler,	//  36  IRQ 20
		(uint32_t)Unused_Handler,	//  37  IRQ 21
		(uint32_t)Unused_Handler,	//  38  IRQ 22
		(uint32_t)Unused_Handler,	//  39  IRQ 23
		(uint32_t)Unused_Handler,	//  40  IRQ 24
		(uint32_t)Unused_Handler,	//  41  IRQ 25
		(uint32_t)Unused_Handler,	//  42  IRQ 26
		(uint32_t)Unused_Handler,	//  43  IRQ 27
		(uint32_t)TIM2_IRQHandler,	//  44  IRQ 28
		(uint32_t)Unused_Handler,	//  45  IRQ 29
		(uint32_t)Unused_Handler,	//  46  IRQ 30
		(uint32_t)Unused_Handler,	//  47  IRQ 31
		(uint32_t)Unused_Handler,	//  48  IRQ 32
		(uint32_t)Unused_Handler,	//  49  IRQ 33
		(uint32_t)Unused_Handler,	//  50  IRQ 34
		(uint32_t)Unused_Handler,	//  51  IRQ 35
		(uint32_t)Unused_Handler,	//  52  IRQ 36
		(uint32_t)Unused_Handler,	//  53  IRQ 37
		(uint32_t)USART2_IRQHandler,	//  54  IRQ 38
		(uint32_t)Unused_Handler,	//  55  IRQ 39
		(uint32_t)EXTI15_10_IRQHandler,	//  56  IRQ 40
		(uint32_t)Unused_Handler,	//  57  IRQ 41
		(uint32_t)Unused_Handler,	//  58  IRQ 42
		(uint32_t)Unused_Handler,	//  59  IRQ 43
		(uint32_t)Unused_Handler,	//  60  IRQ 44
		(uint32_t)Unused_Handler,	//  61  IRQ 45
		(uint32_t)Unused_Handler,	//  62  IRQ 46
		(uint32_t)Unused_Handler,	//  63  IRQ 47
		(uint32_t)Unused_Handler,	//  64  IRQ 48
		(uint32_t)Unused_Handler,	//  65  IRQ 49
		(uint32_t)Unused_Handler,	//  66  IRQ 50
		(uint32_t)Unused_Handler,	//  67  IRQ 51
		(uint32_t)Unused_Handler,	//  68  IRQ 52
		(uint32_t)Unused_Handler,	//  69  IRQ 53
		(uint32_t)Unused_Handler,	//  70  IRQ 54
		(uint32_t)Unused_Handler,	//  71  IRQ 55
		(uint32_t)Unused_Handler,	//  72  IRQ 56
		(uint32_t)Unused_Handler,	//  73  IRQ 57
		(uint32_t)Unused_Handler,	//  74  IRQ 58
		(uint32_t)Unused_Handler,	//  75  IRQ 59
		(uint32_t)Unused_Handler,	//  76  IRQ 60
		(uint32_t)Unused_Handler,	//  77  IRQ 61
		(uint32_t)Unused_Handler,	//  78  IRQ 62
		(uint32_t)Unused_Handler,	//  79  IRQ 63
		(uint32_t)Unused_Handler,	//  80  IRQ 64
		(uint32_t)Unused_Handler,	//  81  IRQ 65
		(uint32_t)Unused_Handler,	//  82  IRQ 66
		(uint32_t)Unused_Handler,	//  83  IRQ 67
		(uint32_t)Unused_Handler,	//  84  IRQ 68
		(uint32_t)Unused_Handler,	//  85  IRQ 69
		(uint32_t)Unused_Handler,	//  86  IRQ 70
		(uint32_t)Unused_Handler,	//  87  IRQ 71
		(uint32_t)Unused_Handler,	//  88  IRQ 72
		(uint32_t)Unused_Handler,	//  89  IRQ 73
		(uint32_t)Unused_Handler,	//  90  IRQ 74
		(uint32_t)Unused_Handler,	//  91  IRQ 75
		(uint32_t)Unused_Handler,	//  92  IRQ 76
		(uint32_t)Unused_Handler,	//  93  IRQ 77
		(uint32_t)Unused_Handler,	//  94  IRQ 78
		(uint32_t)Unused_Handler,	//  95  IRQ 79
		(uint32_t)Unused_Handler,	//  96  IRQ 80
		(uint32_t)Unused_Handler,	//  97  IRQ 81
		(uint32_t)Unused_Handler,	//  98  IRQ 82
		(uint32_t)Unused_Handler,	//  99  IRQ 83
		(uint32_t)Unused_Handler,	// 100  IRQ 84
		(uint32_t)Unused_Handler,	// 101  IRQ 85
		(uint32_t)Unused_Handler,	// 102  IRQ 86
		(uint32_t)Unused_Handler,	// 103  IRQ 87
		(uint32_t)Unused_Handler,	// 104  IRQ 88
		(uint32_t)Unused_Handler,	// 105  IRQ 89
		(uint32_t)Unused_Handler,	// 106  IRQ 90
		(uint32_t)Unused_Handler,	// 107  IRQ 91
		(uint32_t)Unused_Handler,	// 108  IRQ 92
		(uint32_t)Unused_Handler,	// 109  IRQ 93
		(uint32_t)Unused_Handler,	// 110  IRQ 94
		(uint32_t)Unused_Handler,	// 111  IRQ 95
		(uint32_t)Unused_Handler,	// 112  IRQ 96
};

void NMI_Handler(void) {
	assert_failed("NMI_Handler", __LINE__);
}

void HardFault_Handler(void) {
	assert_failed("HardFault_Handler", __LINE__);
}

void MemManage_Handler(void) {
	assert_failed("MemManage_Handler", __LINE__);
}

void BusFault_Handler(void) {
	assert_failed("BusFault_Handler", __LINE__);
}

void UsageFault_Handler(void) {
	assert_failed("UsageFault_Handler", __LINE__);
}

void Unused_Handler(void) {
	assert_failed("Unused_Handler", __LINE__);
}
