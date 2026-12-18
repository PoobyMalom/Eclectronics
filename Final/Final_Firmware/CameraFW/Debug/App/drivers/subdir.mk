################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../App/drivers/Backlight.cpp \
../App/drivers/St7789.cpp 

OBJS += \
./App/drivers/Backlight.o \
./App/drivers/St7789.o 

CPP_DEPS += \
./App/drivers/Backlight.d \
./App/drivers/St7789.d 


# Each subdirectory must supply rules for building sources it contributes
App/drivers/%.o App/drivers/%.su App/drivers/%.cyclo: ../App/drivers/%.cpp App/drivers/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m7 -std=gnu++20 -g3 -DDEBUG -DUSE_PWR_LDO_SUPPLY -DUSE_HAL_DRIVER -DSTM32H750xx -c -I../Core/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32H7xx/Include -I../Drivers/CMSIS/Include -I../FATFS/Target -I../FATFS/App -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Middlewares/Third_Party/FatFs/src -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/MSC/Inc -Og -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-App-2f-drivers

clean-App-2f-drivers:
	-$(RM) ./App/drivers/Backlight.cyclo ./App/drivers/Backlight.d ./App/drivers/Backlight.o ./App/drivers/Backlight.su ./App/drivers/St7789.cyclo ./App/drivers/St7789.d ./App/drivers/St7789.o ./App/drivers/St7789.su

.PHONY: clean-App-2f-drivers

