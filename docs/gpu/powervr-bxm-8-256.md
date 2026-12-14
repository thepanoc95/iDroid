<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# PowerVR B-Series BXM-8-256 (MediaTek MT6855, moto g54 5G)

Status: **refused, not supported.** A moto g54 5G on Android 16 reported it in person: the
runtime refuses the device on its Vulkan API version, before it reads a single feature or
limit, and the small floor cannot change that. This note records the logs, which of the
five vendor files iDroid uses, where the Android 16 vendor image comes from, and what a
patch would have to be. It adds no patch: the change is not a floor tweak.

## The phone

Collected on the phone (iDroid 0.6):

| Item | Value |
| --- | --- |
| Device | motorola moto g54 5G (`cancunf`) |
| SoC | Mediatek MT6855V/AZA (Dimensity 7020) |
| Android | 16 (API 36), build `BP4A.251205.006` |
| Kernel | `5.10.240-DragonHeart` |
| Memory | 3.8 GB (below the 8 GB the guide asks, `KNOWN-ISSUES.md`) |
| GPU | Imagination PowerVR B-Series BXM-8-256 |

The properties below come from a Vulkan Hardware Database report of the same phone model on
Android 16 ([report 46943](https://vulkan.gpuinfo.org/displayreport.php?id=46943)):

| Property | Value |
| --- | --- |
| `deviceName` | `PowerVR BXM-8-256` |
| `vendorID` / `deviceID` | `0x1010` / `0x35010101` |
| `driverID` | `VK_DRIVER_ID_IMAGINATION_PROPRIETARY` |
| `driverName` | `PowerVR B-Series Vulkan Driver` |
| `driverInfo` | `1.15@6133110` |
| `apiVersion` | **1.1.170** (Vulkan 1.1) |
| `conformanceVersion` | 1.2.6.0 |
| `maxComputeWorkGroupInvocations` | **512** |
| `maxComputeSharedMemorySize` | 16384 |
| `maxViewports` | 1 |
| `maxBoundDescriptorSets` | 4 |
| `maxColorAttachments` | 8 |
| `maxFragmentCombinedOutputResources` | 8 |
| `minUniformBufferOffsetAlignment` | 4 |

What it reports that metal2vulkan's runtime can use: `VK_KHR_synchronization2`,
`VK_KHR_timeline_semaphore`, `VK_EXT_descriptor_indexing` (all of it),
`VK_KHR_sampler_ycbcr_conversion`, `VK_KHR_imageless_framebuffer`,
`VK_KHR_shader_draw_parameters`, `VK_KHR_shader_float16_int8` (`shaderInt8`),
`VK_EXT_scalar_block_layout`, `VK_EXT_vertex_attribute_divisor`, `VK_EXT_4444_formats`,
`VK_EXT_custom_border_color`, `VK_EXT_index_type_uint8`, `VK_EXT_line_rasterization`
(rectangular only), `VK_EXT_provoking_vertex`, `VK_EXT_image_robustness`, and
`VK_ANDROID_external_memory_android_hardware_buffer`.

What it does not report, and why that matters: `VK_KHR_dynamic_rendering` and
`VK_KHR_dynamic_rendering_local_read` (so every pass would have to be a `VkRenderPass`),
`VK_EXT_attachment_feedback_loop_layout`, `VK_EXT_shader_tile_image`, and
`VK_EXT_robustness2`'s `nullDescriptor`.

## What the phone says

`files/gpu-host.log`, first attempt (the phone's own driver):

```
reims-vgpu: PowerVR BXM-8-256: the device is below the runtime's floor: it lacks Vulkan 1.1.170, below 1.3
reims-vgpu: MTLCreateSystemDefaultDevice: metal2vulkan-runtime refused it (PowerVR BXM-8-256: the device is below the runtime's floor: it lacks Vulkan 1.1.170, below 1.3); refused (rt-refused-no-device), the first of its kind
gpu-host: no graphics device (status 5)
```

Second attempt (the package's Turnip), and then the CPU:

```
gpu-host: Vulkan through the driver in /data/app/…/lib/arm64/
libidroid_vulkan: the driver /data/app/…/lib/arm64/libvulkan_freedreno.so
reims-vgpu: the loader lists no physical device
```

The refusal is the API version, and it is the first thing `floor.rs` decides:

```rust
pub(crate) const VERSION: u32 = vk::API_VERSION_1_3;   // floor.rs
pub(crate) fn decide_under(device: &Queried, small: bool) -> Result<Capabilities, BelowFloor> {
    if device.version < VERSION {
        return Err(BelowFloor { missing: vec![Missing::Version(device.version)] });
    }
    …
```

So the floor is a **Vulkan 1.3** floor. A 1.1 device is refused there, and no feature or
limit is ever looked at: the workgroups of 512, the missing `shaderOutputLayer`, and the
rest of it play no part in this refusal. `M2V_SMALL_FLOOR` (patch 0019) leaves `VERSION`
alone; it only drops `shaderOutputLayer` and lowers the compute workgroup limits. Setting it
on this phone therefore changes nothing — and it is set only for a watch's system anyway
(`Gpu.java`, second pass).

The Turnip attempt cannot help either. Turnip is Mesa's **Adreno** driver
(`libvulkan_freedreno.so`); on MediaTek hardware its loader lists no physical device, so it
was a driver that can never take this device, tried after the phone's own was refused. The
app now skips it where the SoC is known not to be Qualcomm's (`Gpu.java`, `notQualcommSoC`).

The boot itself was fine: `logcat.txt` shows the app and its settings screen with no crash,
and `ikernel.log` shows the kernel running (battery, torch). iOS drew on the CPU.

## Which of the vendor files iDroid uses

iDroid opens Vulkan through Android's own loader and takes the driver the system selects.
Of the five files in question, three are the driver and two belong to the EGL and gralloc
side that iDroid does not use (no EGL; frames reach the app's layer as an
`AHardwareBuffer`, imported through `VK_ANDROID_external_memory_android_hardware_buffer`).

| File | Used by iDroid | What it is |
| --- | --- | --- |
| `/vendor/lib64/hw/mt6855/vulkan.mtk.so` | yes | the Vulkan 1.1 driver; Android's loader finds it through `ro.hardware.vulkan=mtk` / `ro.board.platform=mt6855` (`/vendor/lib64/hw/vulkan.mtk.so` usually links to it) |
| `/vendor/lib64/mt6855/libsrv_um.so` | yes | the driver's kernel-services user-mode library, a `DT_NEEDED` of `vulkan.mtk.so` |
| `/vendor/lib64/mt6855/libusc.so` | yes | the driver's shader compiler, run by the driver for SPIR-V |
| `/vendor/lib64/hw/mt6855/gralloc.rogue.so` | no | gralloc HAL, for the EGL/GLES window path |
| `/vendor/lib64/mt6855/libPVRMtkutils.so` | no | MediaTek helpers for the EGL/gralloc side |

Nothing needs to be copied into the app. If a device's `/vendor` has these files, the system
loader finds them; if it does not, no number of files in the app's package helps, because
`vulkan.mtk.so` runs against the vendor's kernel driver (`pvrsrvkm`) through its own `/dev`
nodes. Replacing the blobs cannot raise the API version either: the 1.1 is what this
`vulkan.mtk.so` implements, and it is what MediaTek ships for MT6855 on Android 16.

## Where the Android 16 vendor image comes from

Three sources, in the order to try them:

1. **The stock Android 16 firmware for `cancunf`** (`BP4A.251205.006`; Motorola also ships
   `V1TDS35H.83-20-5-…` update lines). Motorola's
   [Software Fix](https://en-us.support.motorola.com/app/softwarefix) downloads the full
   firmware package, which holds the `super` (or per-partition) images. From it:

   ```sh
   # super.img is a logical-partition container
   lpunpack --slot=0 super.img out/            # out/vendor_a.img
   # Android 14 and later use EROFS
   fsck.erofs --extract=vendor-root out/vendor_a.img
   ls vendor-root/lib64/hw/mt6855/ vendor-root/lib64/mt6855/
   ```

   An OTA `payload.bin` works as well:
   `payload-dumper-go -p vendor -o out payload.bin`, then the same `fsck.erofs` step.

2. **A vendor blob tree for the device**, which is a checked-in extraction of exactly these
   files: [PixelOS-Devices-old/vendor_motorola_cancunf](https://github.com/PixelOS-Devices-old/vendor_motorola_cancunf)
   (`proprietary/` holds the blobs, one directory tree per partition) and the Android 16 device
   trees of [ProjectInfinity-X](https://github.com/ProjectInfinity-X) (`cancunf`, blobs and
   firmware at `V1TDS35H.83-20-5-11`). Their `proprietary-files.txt` lists the paths and sha1
   sums, so a file taken this way can be checked against the stock one.

3. **The phone itself** with root: `adb pull /vendor/lib64/mt6855/ …` and
   `adb pull /vendor/lib64/hw/mt6855/ …`. The `hw/` directory is readable on many builds
   without root; `/vendor/lib64/mt6855` usually is not.

Do not commit any of these files to this repository (`AGENTS.md`, "Nothing of Apple's"); they
are vendor binaries, and iDroid reads the ones the phone already has.

## Finding out more

`gpu/host/vulkan-probe` still reports what the phone's own loader exposes, which is useful
for a driver that is refused on a feature rather than on its version:

```sh
scripts/build-gpu.sh probe
adb push build/gpu/host/bin/vulkan-probe /data/local/tmp/vulkan-probe
adb shell chmod 755 /data/local/tmp/vulkan-probe
adb shell /data/local/tmp/vulkan-probe     # identity, 1.0/1.1 features, limits, extensions
```

Here it can only confirm what the log already says: `apiVersion` 1.1.170.

## What a patch would have to do

Not a floor entry. The runtime is written against Vulkan 1.3: it uses dynamic rendering,
`synchronization2`, timeline semaphores and descriptor indexing as core, and its passes and
barriers follow 1.3 rules. Taking a 1.1 device means a second path through the whole runtime,
and this device lacks the extensions that would cover the gap
(`VK_KHR_dynamic_rendering`, `VK_KHR_dynamic_rendering_local_read`,
`VK_EXT_attachment_feedback_loop_layout`, `VK_EXT_shader_tile_image`). That is a port of the
size of the project itself, not a feature that leaves the floor, and it would still be slow:
3.8 GB of memory is below the guide's 8 GB, and this GPU is the phone's low end.

What is worth doing instead, if a user asks:

- `Gpu.java` skips the Turnip attempt where the SoC is known not to be Qualcomm's
  (`notQualcommSoC`: `Build.SOC_MANUFACTURER` and `SOC_MODEL` on Android 12 and later,
  `Build.HARDWARE` on all), since Turnip is Mesa's Adreno driver and can never take a
  MediaTek device. That saves a start and one refused line in the log at every boot where
  the phone's own driver is refused. An SoC that no name matches is still tried, and a
  device with a driver over the floor is unchanged. This is done: it is a host attempt not
  made, not a fix.
- `Gpu.java` is also where the *small floor* second pass lives, and it stays: patch 0019
  exists for the Mali-G78, which meets the 1.3 floor but for two things. A 1.1 device is a
  different case, and setting `M2V_SMALL_FLOOR` there must not be made to look like a fix.

## Reported by users

The same driver runs on other MT6855 phones (Infinix Note 40 Pro+, moto g66j 5G, HONOR BRC-NX1,
vivo V2278A), so all of them are refused the same way. Anything written here from a moto g54
5G log helps those too.

## References

- [Vulkan Hardware Database report 46943](https://vulkan.gpuinfo.org/displayreport.php?id=46943)
  (moto g54 5G, Android 16) — properties, limits, features, extensions.
- [PowerVR forum: B-Series 1.15@6133110 on BXM-8-256, ten Vulkan driver issues](https://forums.imgtec.com/t/powervr-b-series-1-15-6133110-on-bxm-8-256-dimensity-7020-ten-vulkan-driver-issues-with-evidence/4334)
  and the standalone reproducers, [sie9hart/powervr-vulkan-repros](https://github.com/sie9hart/powervr-vulkan-repros).
- [PowerVR forum: broken Vulkan on Android 14–15 for BXM-8-256](https://forums.imgtec.com/t/broken-vulkan-on-android-14-qpr2-qpr3-15-dsu-powervr-bxm-8-256/3987)
  (fixed in the vendor blobs of a later build; the API version stays 1.1).
- [PixelOS vendor tree for cancunf](https://github.com/PixelOS-Devices-old/vendor_motorola_cancunf).
- `docs/gpu/powervr.md` — the C-Series driver, which is above metal2vulkan's floor.
- `gpu/patches/metal2vulkan/0019-*.patch` — the small floor, and why it is not this.
