"""Guard the two Core2 audio bring-up mistakes that are easy to reintroduce.

1. The NS4168 amplifier is enabled through AXP192 GPIO2: 0x92 selects the pin
   function and 0x94 bit2 is the level. Writing 0x93 (the GPIO0-2 LDO register)
   silently leaves the amplifier off -- that shipped once and produced "audio
   data flowing, speaker silent".
2. The factory firmware drives the speaker as 16-bit on the right slot. A 32-bit
   left-slot configuration was also silent on this board.
"""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
axp = (root / 'ui-preview-firmware/main/boards/core2/axp192.c').read_text()
audio = (root / 'ui-preview-firmware/main/boards/core2/audio.inc').read_text()

# Amplifier enable path
assert 'axp192_write(0x93' not in axp, 'speaker must not be toggled through the LDO register 0x93'
assert '0x94' in axp and '0x04' in axp, 'GPIO2 level must be driven through 0x94 bit2'
assert '0x92' in axp, 'GPIO2 pin function must be set before driving the level'

# Speaker slot format
assert 'I2S_DATA_BIT_WIDTH_32BIT' not in audio, 'speaker must stay 16-bit like the factory firmware'
assert 'I2S_STD_SLOT_RIGHT' in audio, 'speaker is wired to the right slot'
assert 'I2S_NUM_1' in audio, 'speaker uses I2S1 because PDM RX owns I2S0'

# Microphone pins must match the factory firmware
assert 'GPIO_NUM_34' in audio and 'GPIO_NUM_0' in audio, 'PDM microphone uses CLK 0 / DIN 34'

# Half duplex: one channel at a time
assert 'i2s_del_channel' in audio, 'switching modes must delete the previous channel'

print('PASS Core2 audio: amp on AXP192 0x92/0x94, 16-bit right slot on I2S1, PDM mic on 0/34')
