<#
.SYNOPSIS
    Flash PillOS to a Blue Pill (STM32F103).

.DESCRIPTION
    Methods:
      stlink  - via ST-Link + OpenOCD (default if openocd is found)
      dfu     - via USB DFU mode + STM32CubeProgrammer CLI
    Falls back to printing exact manual steps when no tool is present.

.EXAMPLE
    .\tools\flash.ps1 -Method stlink
    .\tools\flash.ps1 -Method dfu
#>
param(
    [ValidateSet("stlink", "dfu", "auto")]
    [string]$Method = "auto"
)

$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
$elf  = Join-Path $root "build\PillOS.elf"
$hex  = Join-Path $root "build\PillOS.hex"

if (-not (Test-Path $elf)) {
    Write-Host "[flash] build/PillOS.elf not found - building first..."
    python (Join-Path $root "tools\build.py")
    if ($LASTEXITCODE -ne 0) { exit 1 }
}

function Invoke-STLink {
    $openocd = Get-Command openocd -ErrorAction SilentlyContinue
    if (-not $openocd) { return $false }
    Write-Host "[flash] ST-Link via OpenOCD: $elf"
    & $openocd.Source -f interface/stlink.cfg -f target/stm32f4x.cfg `
        -c "program $elf verify reset exit"
    return ($LASTEXITCODE -eq 0)
}

function Invoke-DFU {
    $cli = "C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe"
    if (-not (Test-Path $cli)) {
        $cmd = Get-Command STM32_Programmer_CLI -ErrorAction SilentlyContinue
        if ($cmd) { $cli = $cmd.Source } else { return $false }
    }
    Write-Host "[flash] USB DFU via STM32CubeProgrammer: $hex"
    Write-Host "[flash] put the board in DFU mode first: BOOT0=1, BOOT1=1, then reset"
    & $cli -c port=USB1 -d $hex -v -rst
    return ($LASTEXITCODE -eq 0)
}

$ok = $false
switch ($Method) {
    "stlink" { $ok = Invoke-STLink }
    "dfu"    { $ok = Invoke-DFU }
    "auto"   {
        if (Invoke-STLink) { $ok = $true }
        elseif (Invoke-DFU) { $ok = $true }
    }
}

if (-not $ok) {
    Write-Host @"
[flash] No flashing tool found automatically. Manual options:

ST-Link (SWD):  wire SWDIO->PA13, SWCLK->PA14, GND->GND, 3.3V->3.3V, then
  openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program build/PillOS.elf verify reset exit"

USB DFU:        set BOOT0=1 and BOOT1=1, tap reset, then flash build/PillOS.hex
                with STM32CubeProgrammer (USB1) or:
  dfu-util -a 0 -s 0x08000000 -D build/PillOS.bin

Serial console after flashing: USB-TTL adapter, 3.3V logic,
  PA9 (TX) -> adapter RX, PA10 (RX) -> adapter TX, GND -> GND, 115200 8N1.
"@
    exit 1
}
Write-Host "[flash] done. Open a serial terminal at 115200 8N1 and enjoy your tiny OS."
