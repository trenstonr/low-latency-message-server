## 20261222_161907

server (thinkpad):

BIOS -> config -> power -> cpu power management -> Off
BIOS -> Security -> virtualization -> ehanced windows biometric security -> off
add `nosmt` to kernel command line

## 20261222_170904

client: 

ethtool -C enp0s31f6 rx-usecs 0
    - disable interrupt coalescing: after receiving a packet, the NIC will wait for some time before raising
      an interrupt to reduce interrupt overhead when receiving many packets

## 20261222_181922

client:

BIOS -> performance -> c-state control -> enable C-State control -> off
BIOS -> performance -> enable intel hyperthread technology -> off
