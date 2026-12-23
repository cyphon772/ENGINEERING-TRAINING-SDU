################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Modules/arm_control.c \
../Modules/chassis_control.c \
../Modules/excavator_app.c \
../Modules/excavator_cmd.c \
../Modules/excavator_ui.c \
../Modules/linear_actuator.c \
../Modules/oled_ssd1306.c \
../Modules/ps2_controller.c \
../Modules/tb6612_channel.c \
../Modules/track_motor.c \
../Modules/turret_motor.c 

OBJS += \
./Modules/arm_control.o \
./Modules/chassis_control.o \
./Modules/excavator_app.o \
./Modules/excavator_cmd.o \
./Modules/excavator_ui.o \
./Modules/linear_actuator.o \
./Modules/oled_ssd1306.o \
./Modules/ps2_controller.o \
./Modules/tb6612_channel.o \
./Modules/track_motor.o \
./Modules/turret_motor.o 

C_DEPS += \
./Modules/arm_control.d \
./Modules/chassis_control.d \
./Modules/excavator_app.d \
./Modules/excavator_cmd.d \
./Modules/excavator_ui.d \
./Modules/linear_actuator.d \
./Modules/oled_ssd1306.d \
./Modules/ps2_controller.d \
./Modules/tb6612_channel.d \
./Modules/track_motor.d \
./Modules/turret_motor.d 


# Each subdirectory must supply rules for building sources it contributes
Modules/%.o Modules/%.su Modules/%.cyclo: ../Modules/%.c Modules/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Modules -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Modules

clean-Modules:
	-$(RM) ./Modules/arm_control.cyclo ./Modules/arm_control.d ./Modules/arm_control.o ./Modules/arm_control.su ./Modules/chassis_control.cyclo ./Modules/chassis_control.d ./Modules/chassis_control.o ./Modules/chassis_control.su ./Modules/excavator_app.cyclo ./Modules/excavator_app.d ./Modules/excavator_app.o ./Modules/excavator_app.su ./Modules/excavator_cmd.cyclo ./Modules/excavator_cmd.d ./Modules/excavator_cmd.o ./Modules/excavator_cmd.su ./Modules/excavator_ui.cyclo ./Modules/excavator_ui.d ./Modules/excavator_ui.o ./Modules/excavator_ui.su ./Modules/linear_actuator.cyclo ./Modules/linear_actuator.d ./Modules/linear_actuator.o ./Modules/linear_actuator.su ./Modules/oled_ssd1306.cyclo ./Modules/oled_ssd1306.d ./Modules/oled_ssd1306.o ./Modules/oled_ssd1306.su ./Modules/ps2_controller.cyclo ./Modules/ps2_controller.d ./Modules/ps2_controller.o ./Modules/ps2_controller.su ./Modules/tb6612_channel.cyclo ./Modules/tb6612_channel.d ./Modules/tb6612_channel.o ./Modules/tb6612_channel.su ./Modules/track_motor.cyclo ./Modules/track_motor.d ./Modules/track_motor.o ./Modules/track_motor.su ./Modules/turret_motor.cyclo ./Modules/turret_motor.d ./Modules/turret_motor.o ./Modules/turret_motor.su

.PHONY: clean-Modules

