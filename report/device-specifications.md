# Team Device Specifications

Fill in one row for each member. Record the actual device used for the benchmarks. For CPU, include physical and logical core counts if available. For storage, record whether the drive is SSD/NVMe or HDD. If the device has more than one GPU or drive, list the one used or all installed devices.

| Team member | Device/model | CPU | Cores (physical/logical) | RAM | Installed GPU(s) | GPU used by graphics run | Storage type and size | Operating system/version | C compiler/version and flags |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Youssef Mohamed Mahmoud Abdelhamid | MSI Thin 15 B13UC | 13th Gen Intel Core i7-13620H | 10 physical / 16 logical | 14 GiB recognized by Ubuntu (`free -h`) | Intel UHD Graphics (integrated); NVIDIA GeForce RTX 3050 Mobile | Intel UHD Graphics (confirmed by user; benchmark detector reported `unknown`) | Samsung MZVL4512HBLU-00BTW NVMe SSD, 476.9 GiB (512 GB nominal) | Ubuntu 26.04.1 LTS | GCC 15.2.0; `-O2 -std=c11 -Wall -Wextra -Wpedantic` |
| Youssef Diaa Abdelmohsen Mahmoud Elghanam | Apple MacBook Air M4 (2025) | Apple M4 (ARM64) | 10 physical / 10 logical (4P + 6E) | 16 GB unified memory | Apple M4 (10-core integrated GPU) | Apple M4 (10-core integrated GPU) | Apple 512 GB SSD (APFS) | macOS 26.5.2 | Apple clang version 17.0.0 (clang-1700.6.3.2); -O2 -std=c11 -Wall -Wextra -Wpedantic |
| Mohamed Mahmoud Mohamed Ismail Ahmed | Dell G15 5515 | AMD Ryzen 7 5800H | 8 physical / 16 logical | 7.4 GiB usable (Windows) | AMD Radeon Graphics (integrated); NVIDIA GeForce RTX 3050 Ti Laptop GPU | AMD Radeon Graphics (D3D12 via WSL2) | WDC PC SN530 NVMe SSD, 476.9 GiB (512 GB nominal) | Windows 11 Home + WSL2 Ubuntu 24.04 | GCC 13.3.0; -O2 -std=c11 -Wall -Wextra -Wpedantic |
| Abdullah Ahmed Elsherbiny | Dell Inspiron 15 5510 | 11th Gen Intel Core i7-11390H @ 3.40GHz | 4 physical / 8 logical | 7.5 GiB recognized by Ubuntu (`free -h`) | 0000:00:02.0 VGA compatible controller: Intel Corporation TigerLake-LP GT2 [Iris Xe Graphics] (rev 03) | Intel Iris Xe Graphics (only GPU installed; benchmark detector reported `unknown`) | SK hynix BC711 NVMe SSD, 476.9 GiB (512 GB nominal) | Ubuntu 24.04.5 LTS | GCC 13.3.0; `-O2 -std=c11 -Wall -Wextra -Wpedantic` |
| Adham Bahaa Eldin Hamada | HP ZBook Studio G7 Mobile Workstation | Intel Core i7-10850H @ 2.70GHz | 6 physical / 12 logical | 32 GB installed (31.8 GB usable in Windows; 15 GiB available to WSL2) | Intel UHD Graphics (integrated); NVIDIA Quadro T1000 with Max-Q Design | Intel UHD Graphics (D3D12 via WSL2; benchmark detector reported `unknown`) | KIOXIA KBG40ZNS512G NVMe SSD, 476.9 GiB (512 GB nominal) | Windows 11 Pro (10.0.26100) + WSL2 Ubuntu 26.04 LTS | GCC 15.2.0; `-O2 -std=c11 -Wall -Wextra -Wpedantic` |

## How to find the specifications

### macOS

1. Open the Apple menu, then **System Settings > General > About > System Report**.
2. In **Hardware**, record the model/chip, processor/core information, and memory.
3. In **Graphics/Displays**, record the GPU. In **Storage**, record the drive and capacity. The macOS version is shown in **About**.
4. Alternatively, open Terminal and run:

   ```sh
   system_profiler SPHardwareDataType SPDisplaysDataType SPStorageDataType SPSoftwareDataType
   ```

Apple's [System Information guide](https://support.apple.com/guide/system-information/system-information-syspr35536/mac) explains how to open and inspect the system report.

### Ubuntu

Open Terminal and run these commands:

```sh
lscpu
free -h
lspci | grep -Ei 'VGA|3D|Display'
lsblk -d -o NAME,ROTA,SIZE,MODEL
cat /etc/os-release
```

From the output, record CPU model and core counts from `lscpu`, installed RAM from `free -h`, GPU model from `lspci`, drive model and size from `lsblk`, and distribution/version from `/etc/os-release`. In `lsblk`, `ROTA` is `0` for a non-rotating drive (typically SSD/NVMe) and `1` for a rotating HDD. If `lspci` is unavailable, install the `pciutils` package. If the graphics CSV says the active GPU is unknown, install `mesa-utils` and rerun the graphics benchmark; its `glxinfo -B` fallback records the OpenGL renderer.

### Windows 10/11

1. Open **Settings > System > About** to find the processor, installed RAM, device model, and Windows edition/version.
2. Open **Task Manager > Performance** to see the CPU core counts, GPU model, and drive type. Select each disk and note its SSD/HDD type and capacity.
3. For more detail, press **Windows+R**, enter `msinfo32`, and check **System Summary** and **Components > Display > Storage**.
4. Or run this in PowerShell to print key fields:

   ```powershell
   Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores,NumberOfLogicalProcessors
   Get-CimInstance Win32_ComputerSystem | Select-Object @{Name='RAM_GB';Expression={[math]::Round($_.TotalPhysicalMemory/1GB,1)}}
   Get-CimInstance Win32_VideoController | Select-Object Name
   Get-PhysicalDisk | Select-Object FriendlyName,MediaType,@{Name='Size_GB';Expression={[math]::Round($_.Size/1GB,1)}}
   Get-ComputerInfo | Select-Object WindowsProductName,WindowsVersion,OsBuildNumber
   ```

Microsoft's [device information guide](https://support.microsoft.com/en-au/windows/experience/find-information-about-your-windows-device) describes the Settings pages, and its [System Information guide](https://support.microsoft.com/en-gb/windows/experience/description-of-microsoft-system-information-msinfo32-exe-tool) explains `msinfo32`.

## How to save your information in this Markdown file

Open `report/device-specifications.md` in a text editor such as VS Code, Notepad, or TextEdit in plain-text mode. Replace each `[fill in]` cell in the table with the corresponding value. Keep the vertical bars (`|`) between columns, then save the file with the `.md` extension. Do not paste the full command output into the table; copy only the requested values. This file is the team's device-specifications record and can be included in the final report.
