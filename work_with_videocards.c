#include <windows.h>
#include <stdio.h>

#include "work_with_videocards.h"

// ==========================
// FOR NVIDIA CARDS
// ==========================

typedef void *nvmlDevice_t;
typedef int (*nvmlInit_t)(void);
typedef int (*nvmlShutdown_t)(void);
typedef int (*nvmlDeviceGetHandleByIndex_t)(unsigned int, nvmlDevice_t*);
typedef int (*nvmlDeviceGetTemperature_t)(nvmlDevice_t,int,unsigned int*);

static int is_nvidia(void) {
	
}

int try_nvidia_temp(unsigned int* out_temp) {
	
	//try load library from System32 and one other path
	HMODULE hNvml = LoadLibraryA("nvml.dll");
	if (!hNvml) hNvml = LoadLibraryA("C:\\Program Files\\NVIDIA Corporation\\NVSMI\\nvml.dll");
	if (!hNvml) return -1;

	nvmlInit_t init = (nvmlInit_t)GetProcAddress(hNvml,"nvmlInit_v2");
	nvmlShutdown_t shutdown = (nvmlShutdown_t)GetProcAddress(hNvml,"nvmlShutdown");
	nvmlDeviceGetHandleByIndex_t getHandle = (nvmlDeviceGetHandleByIndex_t)GetProcAddress(hNvml, "nvmlDeviceGetHandleByIndex_v2");
	nvmlDeviceGetTemperature_t getTemp = (nvmlDeviceGetTemperature_t)GetProcAddress(hNvml, "nvmlDeviceGetTemperature");

	int res = -1;
	if (init && shutdown && getHandle && getTemp && init() == 0)/*if all ok*/ {
		nvmlDevice_t dev;
		if (getHandle(0, &dev) == 0 && getTemp(dev, 0, out_temp) == 0) /*if handle or temp == 0 then just return 0*/ {
			res = 0;
		}
		shutdown(); //shutdown after all
	}
	FreeLibrary(hNvml); //free library from memory
	return res; //return result
}

// ==========================
// FOR AMD CARDS
// ==========================

//requires move function of malloc
typedef void* (_stdcall* ADL_MAIN_MALLOC_CALLBACK)(int);
void* _stdcall ADL_Main_Memory_Alloc(int iSize) { return malloc(iSize); }

typedef struct {
	int iSize;
	int iTemperature;
} ADLTemperature;

typedef int (*ADL_Main_Control_Create_t)(ADL_MAIN_MALLOC_CALLBACK,int);
typedef int (*ADL_Main_Control_Destroy_t)(void);
typedef int (*ADL_Overdrive5_Temperature_Get_t)(int iAdapterIndex, int iThermalControllerIndex, ADLTemperature* lpTemperature);

int try_amd_temp(unsigned int* out_temp) {
	//try load library from System32
	HMODULE hAdl = LoadLibraryA("atiadlxx.dll");
	if (!hAdl) return -1;

	ADL_Main_Control_Create_t create = (ADL_Main_Control_Create_t)GetProcAddress(hAdl, "ADL_Main_Control_Create");
	ADL_Main_Control_Destroy_t destroy = (ADL_Main_Control_Destroy_t)GetProcAddress(hAdl, "ADL_Main_Control_Destroy");
	ADL_Overdrive5_Temperature_Get_t getTemp = (ADL_Overdrive5_Temperature_Get_t)GetProcAddress(hAdl, "ADL_Overdrive5_Temperature_Get");

	int res = -1;
	if (create && destroy && getTemp && create(ADL_Main_Memory_Alloc, 1) == 0)/*if all okay*/ {
		ADLTemperature adlTemp = { 0 };
		adlTemp.iSize = sizeof(ADLTemperature);

		if (getTemp(0, 0, &adlTemp) == 0) {
			*out_temp = (unsigned int)(adlTemp.iTemperature / 1000);
			res = 0;
		}
		destroy();
	}
	FreeLibrary(hAdl);
	return res;
}

int try_universal_temp(unsigned int* out_temp) {
	if (try_nvidia_temp(out_temp) == 0) return 0;
	if (try_amd_temp(out_temp) == 0) return 0;
	return -1;
}