# Version History

## Version 1.7.0

- New features:
  - Added `ecrt_slave_config_pdo_mode()` to select whether a slave's PDO
    assignment and PDO configuration are read from resp. written to it via
    CoE, for slaves with a fixed or otherwise well-known PDO layout.
  - Added SII caching functionality with the kernel module parameter
    `sii_caching`, the configuration variable `SII_CACHING` and the API
    method `ecrt_master_sii_caching()`.
  - The command-line tool supports JSON output (`--json`) for the commands
    `config`, `data`, `domains`, `master`, `pdos`, `sdos` and `slaves`.
  - Process data of a sync manager that exceed the maximum datagram size
    are split into several datagrams.
  - `ethercat foe_read` honors `--output-file`.
- Reworked the mailbox handling to support multiple mailbox protocols per
  slave:
  - Common mailbox receive state machine for CoE, FoE, SoE, EoE and VoE.
  - Mailbox buffers are allocated only once per slave.
  - Mailbox error responses are reported instead of running into timeouts.
  - Fixed several leaks of the mailbox read lock (CoE, VoE, EoE, aborted
    requests) and made the lock usable in realtime context.
  - Clear slave mailboxes after a re-scan.
  - Warn about overwritten, unfetched mailbox messages.
  - EoE: Separate buffer for set IP parameter responses, so that they are
    not dropped by the EoE handler any more.
- Security fixes against malicious subdevices:
  - Protected `rec_size` calculation in FoE.
  - Check for malicious EoE frame details.
- Distributed clocks:
  - `ecrt_master_select_reference_clock()` takes effect immediately and
    re-calculates the transmission delays relative to the selected clock.
  - Warn if DC slaves are located in front of the reference clock.
  - Pre-fill the DC sync datagram with the application time, so that DC
    slaves in front of the reference clock are no longer disturbed by a
    zero system time.
  - `ecrt_master_reference_clock_time()` detects a sync datagram that did
    not pass the reference clock, and does not print routine errors (no
    reference clock or no reference clock time yet) any more (#231).
  - Documented the frame-order limitation of the reference clock and
    improved the `ecrt_slave_config_dc()` documentation.
- Master robustness:
  - Protect datagram receiving mechanism against re-ordering.
  - Prevent creating datagrams that are too large for one frame.
  - Fixed lost or shared external datagrams that could corrupt SII
    reading.
  - Fixed insufficient re-allocation of SoE request buffer.
  - Redundancy: Send SDO, SoE, FoE, EoE, VoE and SII write requests via
    the device the slave is reachable through, so that slaves behind a
    ring break can still be accessed.
  - Enlarged the transmit ring from 2 to 8 socket buffers and made its
    size configurable with `--with-tx-ring-size`. Most native drivers pass
    the buffers to DMA without copying, so more than two frames per cycle
    could be corrupted. A warning is emitted once if a cycle sends more
    frames than the ring holds.
  - Fixed segmented SDO download: If an emergency (or an EoE frame with
    EoE disabled) was received while waiting for a download segment
    response, the FSM continued with the wrong state.
  - Read the mailbox sizes also for slaves without CoE, so that SoE, FoE
    and EoE work after a re-scan in operation phase.
  - Return the SoE error code to userspace if a request failed.
- Command-line tool:
  - Heuristic decoding of strings originating from SII and CoE.
- Userspace library:
  - The EoE IP functions are exported also with `--disable-eoe` and return
    `-EOPNOTSUPP` there.
  - Use `str.read()` to read into `char*` (deprecated in C++20).
- Fake library:
  - The PDOs of a sync manager are packed bitwise in the domain (like the
    real master) instead of padding each PDO to full bytes. Applications
    can now use pointer arithmetic over consecutive bit-sized PDOs.
    The RtIPC interface to simulators is unchanged: there is still one
    byte-aligned variable per PDO.
  - The domain layout follows the PDO assignment order (like the real
    master) instead of the ascending PDO index. Offsets change for
    configurations with a non-ascending PDO order; applications using the
    offsets returned by the registration functions are not affected.
  - `ecrt_slave_config_pdos()` replaces a previous configuration of a sync
    manager instead of adding the PDO entries again.
  - `ecrt_slave_config_reg_pdo_entry_pos()` interprets the PDO position
    correctly; it failed before.
  - Registering an unaligned PDO entry without `bit_position` fails before
    the sync manager is mapped into the domain.
  - Built with `-std=c++11` to support older compilers.
- Device drivers:
  - Added native drivers for kernel 6.18: 8139too, e100, e1000, e1000e,
    genet, igb, igc, r8169 and stmmac / dwmac-intel.
  - Added igb and igc for kernel 6.8.
  - e1000e: Fixed the receiver hanging after a link loss.
  - igc, stmmac: Fixed build with SUSE kernel 6.12 (Leap 16.1).
  - Added macb (Cadence GEM / RP1) driver for kernel 6.18, improved its
    performance and made its RX path allocation-free to avoid receive
    latency spikes under host memory pressure. Included it in the device
    driver table and fixed a `CONFIG_MACB_USE_HWSTAMP` build issue.
  - ccat: Backported fixes from Beckhoff, unload `ec_bhf` before loading
    CCAT, include `suse_version.h` only for kernels >= 5.14.
  - r8169: Avoid writing invalid MAC onto the NIC on removal.
  - stmmac: Reacted to API changes during Linux 6.12.
  - dwmac-intel: Fixed build with Linux 6.1.167 and later; build it on x86
    only.
  - genet (6.18): Fixed the default RX ring index.
  - generic: `kernel_bind()` compatibility with Linux 6.18.57 and later.
  - generic: Send frames non-blocking.
- Kernel compatibility:
  - Use `strscpy` instead of the deprecated `strncpy` in kernel space,
    with a fallback for Linux < 4.2.
  - Adapted debug ring to kernel 5.6+ time API changes.
- Build:
  - Added `--enable-examples` to select whether to build the example
    modules (default: yes).
  - Added `--enable-package-metadata` to embed an ELF package note into
    the libraries and the tool (default: yes, if supported).
  - Clang build fixes.
  - Support Python < 3.5 in `create_driver_table.py`.
- Development and CI:
  - Added unit tests (`make check`) for the command-line tool and the fake
    library, run in CI and pre-commit.
  - Added cpplint and markdown checks in pre-commit and CI; improved and
    formatted the markdown documents.
  - Use an own pre-commit container with cache in CI; it checks merge
    request changes only.
  - Added a test build for kernel 6.18.
  - Added GitLab issue and merge request templates and contribution rules
    for AI-assisted changes.

## Version 1.6.14

- Fixed segmented SDO download: If an emergency (or an EoE frame with
  EoE disabled) was received while waiting for a download segment
  response, the FSM continued with the wrong state.
- Fixed error handling of `ec_slave_mbox_fetch()` in the VoE handler.
- Fixed setting the wrong request's state on EoE cleanup.
- Library: Always export the `ecrt_slave_config_eoe_*()` functions;
  they return `-EOPNOTSUPP` when EoE is disabled. This fixes linking
  with lld and `--disable-eoe`.
- Adapted the generic driver to the `kernel_bind()` API change in
  Linux 6.18.57.
- Fixed igc and stmmac drivers for SUSE Linux Enterprise / openSUSE
  Leap 16.1 kernel 6.12 (SLFO 1.3 backports).
- ccat: Include `suse_version.h` only for kernels >= 5.14.
- Build dwmac-intel only on x86.
- Build fake library with `-std=c++11` to support older compilers.

## Version 1.6.13

- Made the macb (Cadence GEM) EtherCAT RX path allocation-free to
  avoid receive latency spikes under host memory pressure.
- Included macb in the device driver table and fixed a
  `CONFIG_MACB_USE_HWSTAMP` build issue.
- Use `strscpy` instead of the deprecated `strncpy` in kernel space,
  with a fallback for Linux < 4.2.
- Added a test build for kernel 6.18.
- Improved `ecrt_slave_config_dc()` documentation.
- Adopted the CPPlint configuration of stable-1.7, fixed CPPlint
  complaints and added exceptions for device drivers.
- Use an own pre-commit container with cache in CI.

## Version 1.6.12

- Backported CCAT fixes from Beckhoff

## Version 1.6.11

- Protect datagram receiving mechanism against re-ordering
- Prevent creating datagrams that are too large for one frame
- Reacted to stmmac API changed during Linux 6.12
- Adapted debug ring to kernel 5.6+ time API changes
- Use str.read() to read into char* (deprecated in C++20)
- Unload `ec_bhf` before loading CCAT
- Added cpplint checks in pre-commit and CI tests.
- Improved and formatted markdown documents and added pre-commit checks

## Version 1.6.10

- Added RasPi 5 macb (Cadence GEM / RP1) driver for kernel 6.18.
- Added igb and igc for kernel 6.8
- Security fixes against malicious subdevices
  - Protected `rec_size` calculation in FoE.
  - Check for malicious EoE frame details.
- Avoid writing invalid MAC onto r8169 NIC on removal
- Fixed insufficient re-allocation of SoE request buffer.

## Version 1.6.9

- Protect datagram injection mechanism against re-ordering.
- Fixed for genet and igb drivers for openSUSE Leap 16.0 kernel 6.12.
- tty: Implemented new timer interface since kernel 6.15.
- Do not require .config to exist in kernel sources.
- Fix: Attach slaves before calculating DCs.
- Discard EoE traffic in CoE statemachine, if EoE is disabled.
- Support for Linux 6.19
- Added `--with-kmod-dir` and `--with-ip-cmd` configuration switches
  to specify the paths of the tools used in the `ethercatctl` script.
- Changed the default path of the `ip` command to `/sbin/ip`.

## Version 1.6.8

- Fixed usage of `FAKE_EC_HOMEDIR` variable in fake library.

## Version 1.6.7

- Completed API methods in fake library
- Fix igb for openSUSE 15.6 (kernel 6.4)

## Version 1.6.6

- Added Ethernet drivers for kernels 6.4 and 6.12.
- Added missing functions to fake user library.
- Use sint(32) notation in EtherLab output driver
- Added CONTRIBUTING.md

## Version 1.6.5

- Implemented interface changes of Linux 6.15.

## Version 1.6.4

- igc: Set RX descriptor write-back threshold to 1
- Avoid rescan on non-responding slave
- Do not touch AL state of EoE slaves
- Warn if `FAKE_EC_NAME` is not set
- Added configuration switch to disable init.d files
- Fixed FakeEtherCAT operation with multiple masters
- Add `UPDOWN_INTERFACES` option to `ethercat.conf`
- Improvements to the build system
- Fix obsolete warnings on bootstrap
- Explicitly check for pkg-config macros
- Many documentation improvements (thanks to Nicola Fontana)

## Version 1.6.3

- Fix ccat for aarch64 >= 6.11.0
- Removed domain information from libfakeethercat RtIPC paths
- Remove unnecessary inline statement causing build `-O0` problems
- Fixed some compiler warnings
- Added static keywords to internal functions

## Version 1.6.2

- Fixed typo in bash completion.
- Directly include `soe_error_codes` into `SoeCommand.cpp`
- Fixed check of non-zero bit offset in libfakeethercat

## Version 1.6.1

- Added libfakeethercat to simulate Process Data of EtherCAT Slaves.

## Version 1.6.0

- Added all native Ethernet drivers for kernels 5.14 and 6.1.
- Dropped support for kernels < 3.0.
- Allow to query the scanning progress via API.
- Added EoE set IP command via command-line-tool.
- Changed the default AL state change timeout from 5 to 10 s.

## Back-ports since version 1.5.2

- Added feature flag API.
- Fixed FoE timeout calculation bug.

## Version 1.5.2

- API extensions (find the complete description in `include/ecrt.h`)
  - Added redundancy features; enable using `--with-devices`.
  - Re-designed and seamlessly integrated RTDM interface.
  - Added `ecrt_sdo_request_index()` method to change index and subindex.
  - Changed the data types of the shift times in `ecrt_slave_config_dc()` to
    `int32_t` to correctly display negative shift times.
  - Added API for querying CoE emergency requests.
  - Added interface to read/write register contents; re-worked register
    requests.
  - Added interface to select the reference clock and to sync to it.
  - Exported `ecrt_domain_size()` to userspace.
  - Added `ecrt_slave_config_reg_so_entry_pos()` to register non-unique PDO
    entries.
- Ethernet drivers
  - Added 8139too driver for 3.0, 3.2, 3.4.
  - Added r8169 driver for 2.6.36 (J. Kunz), 3.2 (J. Kunz), 3.4 (F. Pose).
  - Added e1000 driver for 3.0, 3.4.
  - Added e1000e driver for 3.2 (J. Kunz), 3.4 (F. Pose).
  - Added e100 driver for 3.0, 3.4.
  - Fixes regarding 8139too driver for 2.6.36.
  - Some fixes for all e1000 and e1000e drivers.
- General behaviour
  - Avoided semaphore locking from userspace/rtdm library: Implemented
    datagram ring instead of queue.
  - Assign SII to PDI during PREOP transition; Introduced
    `--enable-sii-assign` to switch this on.
  - Avoided re-allocating memory in userspace library implementations of
    `ecrt_sdo_request_state()` and in VoE handlers.
  - Send sync datagrams only if reference clock is found.
  - Adjusted some DC clock discipline parameters.
  - Fixed AL status code lookup.
  - Fixed some `ioctl()` return values and permissions.
  - Fixed FoE data OpCode, thanks to R. Roesch.
  - Fixed and improved cancelling requests when clearing configuration.
  - Using common wait queue for requests.
  - Removed some unnecessary request types.
  - Output slave FSM datagram statistics.
  - Removed some state-dependent datagram skip messages.
  - Immediately restart slave FSM on several failed requests.
  - Reset master state machine when going to orphaned phase.
- Command-line tool:
  - Show complete access flag in config view.
  - Added EtherLab skin for `ethercat pdos` command.
  - Fixed 'String too large' bug.
- Infrastructure:
  - Added `AM_PROG_AR` necessary for autoconf 1.12.
  - Avoided use of `AM_CFLAGS`, which is not used in some situations.
  - Added vmalloc() include fix for ARM architecture, thanks to Andrea Scian.
  - Install ethercat service to multi-user target by default.
  - Fixed COPYING.LESSER to be LGPL 2.1 (like in file headers).
  - More detailed output of configure script.
  - Added `rtai_rtdm_dc` example, thanks to Graeme Foot.

## Version 1.5.1

- Fixed reset of `allow_scanning` flag if `ecrt_master_activate()` was not
  called.
- Fixed missing distribution for r8169 for 2.6.32 and e1000 driver for 2.6.31.
- Added e100 for 2.6.35.
- Added r8169 driver for 2.6.35 (F. Pose).
- Added e1000e driver for 2.6.35 (F. Pose).
- Added fix for ESC port order (DC delay calculation).
- Added e1000 driver for 2.6.35.

## Version 1.5.0

- Added a userspace library for accessing the application interface. This
  library is licensed under LGPLv2.
- Added distributed clocks support.
- Added watchdog configuration via application interface (thanks to J. Mohre).
- Added VoE mailbox protocol support.
- Added SoE mailbox protocol support.
- Improved the callback mechanism. `ecrt_master_callbacks()` now takes two
  callback functions for sending and receiving datagrams.
  `ecrt_master_send_ext()` is used to execute the sending of non-application
  datagrams.
- Separated datagram initialization from filling the payload with zeros.
  Introduced new method `ec_datagram_zero()` for that.
- Added `phy_read` and `phy_write` commands to `ethercat` tool.
- Added e100 driver for Intel PRO/100 NICs.
  - Added e100 driver for 2.6.27.
  - Added e100 driver for 2.6.28, thanks to Kim. H. Madsen.
  - Added e100 driver for 2.6.29, thanks to Andre Puschmann.
  - Added e100 driver for 2.6.31.
  - Added e100 driver for 2.6.32.
  - Added e100 driver for 2.6.33, thanks to J. Kunz.
  - Added e100 driver for 2.6.37.
- Added 8139too driver for kernels 2.6.25 (F. Pose), 2.6.26 (M. Luescher),
  2.6.27, 2.6.28, 2.6.29 (M. Goetze), 2.6.31 (F. Pose), 2.6.32 (F. Pose),
  2.6.33 (J. Kunz), 2.6.34 (Malcolm Lewis), 2.6.35 (B. Benner),
  2.6.36 (F. Pose) and 2.6.37 (F. Pose).
- Added e1000 driver for 2.6.26 (M. Luescher), 2.6.27, 2.6.28, 2.6.29, 2.6.32,
  2.6.33 (J. Kunz), 2.6.35, 2.6.37.
- Added r8169 driver for 2.6.24, 2.6.27, 2.6.28, 2.6.29, 2.6.31, 2.6.32
  (Robbie K), 2.6.33 (J. Kunz), 2.6.35, 2.6.37.
- Added e1000e driver for 2.6.32, 2.6.33, 2.6.34 (thanks to Siwei Zhuang).
- Debug interfaces are created with the Ethernet addresses of the attached
  physical device.
- Improved error case return codes of many functions.
- Implemented the File Access over EtherCAT (FoE) mailbox protocol, thanks to
  O. Zarges.
- Going to the Bootstrap state is now supported by the state machines and the
  command-line tool.
- Added `ecrt_open_master()` and `ecrt_master_reserve()` separation for
  the userspace library (thanks to Martin Troxler).
- Added bus information interface (methods `ecrt_master()`,
  `ecrt_master_get_slave()`, `ecrt_master_get_sync_manager()`,
  `ecrt_master_get_pdo()` and `ecrt_master_get_pdo_entry()`) to get
  information about the currently connected slaves and the PDO entries
  provided (thanks to Martin Troxler and Stefan Weiser).
- Added `ecrt_master_sdo_download()` and `ecrt_master_sdo_upload()`
  methods to let an application transfer SDOs before activating the master
  (thanks to Stefan Weiser).
- Fixed SDO upload segment response (thanks to Christoph Peter).
- Fixed SDO upload segment response for 10 bytes mailbox length (thanks to
  Joerg Mohre).
- SDO entry access rights are shown in `ethercat sdos`.
- Added 64-bit data access macros to application header.
- Added debug level for all masters as a module parameter. Thanks to Erwin
  Burgstaller.
- Clear slave list on link down.
- Output device link state in `ethercat master`.
- Added `ethercat graph` command which outputs the bus topology in
  DOT language.
- Changed `EC_MAX_SII_SIZE` to 4096.
- `ethercat xml` creates valid XML `<EtherCATInfoList>` for more than one
  slave (thanks to E. Burgstaller).
- Added `ethercat eoe` command to display Ethernet over EtherCAT statistics.
- Added `ethercat cstruct` command to output PDO information in C language.
- Significantly improved EoE bandwidth by running EoE processing in a kthread.
- Switched version control from Subversion to Mercurial.
- Implemented CompleteAccess for SDO downloads.
- ethercat tool is now able to handle multiple masters. The `--masters` option
  supports ranges like `0,3,8-10`.
- A sync manager is always enabled, if it contains registered process data.
- Added a configuration switch `--enable-wildcards` to use `0xffffffff` as a
  wildcard for vendor ID and product code.
- Added support for systemd.

## Version 1.4.0

- Fixed race condition in jiffy-based frame timeout calculation.
- Fixed race condition concerning the `ec_slave_config_state->operational`
  flag.
- Fixed wrong calculation of the expected working counter if the process data
  of a domain span several datagrams.
- Fixed a kernel oops when a slave configuration is detached while the actual
  configuration is in progress.
- Fixed typo in logging output.
- Removed 'bashisms' from init script ('function' keyword).
- Fixed bug in e1000 drivers. Memory was allocated when sending the first
  frame.
- Modified licence headers to avoid conflicts with the GPL.
- Restricted licence to GPLv2 only.
- Fixed spelling of 'PDO', 'SDO' (all uppercase) and 'xx over EtherCAT'
  (without hyphens).

## Version 1.4.0-rc3

- Ported the master thread to the kthread interface.
- Added missing semaphore `up()` in an `ioctl()`. In rare cases, the master
  semaphore was not released.
- Minor fix in `slaves` command that fixed duplicate display of supported
  mailbox protocols.
- The SDO Information Service is only queried, if the slave has the
  corresponding SII bit set.
- Added some missing header files in the command-line-tool code.
- Removed unstable e100, forcedeth, and r8169 drivers.

## Version 1.4.0-rc2

- Fixed a deadlock causing race condition concerning thread signaling when the
  master thread had no opportunity to run, but shall be killed immediately
  after creation.
- Added missing `up()`s causing a semaphore being not released in some rare
  cases.
- Minor fixes.
- Removed some deprecated files.

## Version 1.4.0-rc1

- Realtime interface changes:
  - Replaced `ec_slave_t` with `ec_slave_config_t`, separating the bus
    configuration from the actual slaves. Therefore, renamed
    `ecrt_master_get_slave()` to `ecrt_master_slave_config()`.
  - Replaced slave address string with alias and position values. See
    `ecrt_master_slave_config()`.
  - Removed `ecrt_master_get_slave_by_pos()`, because it is no longer
    necessary due to alias/position addressing.
  - Added `ec_slave_config_state_t` for the new method
    `ecrt_slave_config_state()`.
  - Process data memory for a domain can now be allocated externally. This
    offers the possibility to use a shared-memory region. Therefore, added the
    domain methods `ecrt_domain_size()` and `ecrt_domain_external_memory()`.
  - PDO entry registration functions do not return a process data pointer, but
    an offset in the domain's process data. In addition, an optional bit
    position can be requested. This was necessary for the external domain
    memory. An additional advantage is, that the returned offset is
    immediately valid. If the domain's process data is allocated internally,
    the start address can be retrieved with `ecrt_domain_data()`.
  - Replaced `ecrt_slave_pdo_mapping/add/clear()` with
    `ecrt_slave_config_pdo_assign_add()` to add a PDO to a sync manager's PDO
    assignment and `ecrt_slave_config_pdo_mapping_add()` to add a PDO entry to
    a PDO's mapping. `ecrt_slave_config_pdos()` is a convenience function for
    both, that uses the new data types `ec_pdo_info_t` and
    `ec_pdo_entry_info_t`. PDO entries, that are mapped with these functions
    can now immediately be registered, even if the bus is offline.
  - Renamed `ec_bus_status_t`, `ec_master_status_t` to `ec_bus_state_t` and
    `ec_master_state_t`, respectively. Renamed `ecrt_master_get_status()` to
    `ecrt_master_state()`, for consistency reasons.
  - Added `ec_domain_state_t` and `ec_wc_state_t` for a new output parameter
    of `ecrt_domain_state()`. The domain state object does now contain
    information, if the process data was exchanged completely.
  - Former "PDO registration" meant PDO entry registration in fact, therefore
    renamed `ec_pdo_reg_t` to `ec_pdo_entry_reg_t` and
    `ecrt_domain_register_pdo()` to `ecrt_slave_config_reg_pdo_entry()`.
  - Removed `ecrt_domain_register_pdo_range()`, because it's functionality
    can be reached by specifying an explicit PDO assignment/mapping and
    registering the mapped PDO entries.
  - Added an SDO access interface, working with SDO requests. These can be
    scheduled for reading and writing during realtime operation.
  - Exported `ecrt_slave_config_sdo()`, the generic SDO configuration
    function.
  - Removed the `bus_state` and `bus_tainted` flags from `ec_master_state_t`.
- Device interface changes:
  - Moved device output parameter of `ecdev_offer()` to return value.
- Replaced the Sysfs interface with a new `ethercat` command-line tool, that
  communicates with the master via a character device and ioctls. The device
  is created via udev. The tool is able to
  - Write alias addresses.
  - Show the bus configuration.
  - Output binary domain process data.
  - Set the master's debug level.
  - Show domain information.
  - Show master information.
  - List PDO assignment/mapping.
  - Write an SDO entry.
  - List SDO dictionaries.
  - Read an SDO entry.
  - Output a slave's SII contents.
  - Write slave's SII contents.
  - Show slaves.
  - Request slave states.
  - Generate slave information xmls.
- Removed include/ecdb.h.
- Using the timestamp counter is now optional (configure `--enable-cycles`),
  because it is only available on Intel architectures.
- SDO dictionaries will now also be fetched in operation mode.
- SII write requests will now also be processed in operation mode.
- Mapping of PDO entries is now supported.
- Current PDO assignment/mapping is now read via CoE during bus scan, using
  direct SDO access, independent of the dictionary.
- Network driver news:
  - Added 8139too driver for kernel 2.6.22, thanks to Erwin Burgstaller.
  - Added 8139too driver for kernel 2.6.23, thanks to Richard Hacker.
  - Added 8139too driver for kernel 2.6.24.
  - Added e1000 driver for kernel 2.6.22.
  - Added e1000 driver for kernel 2.6.24, thanks to Matthias Luescher.
  - Added alpha support for the Realtek r8169 chipset, thanks to Scott
    Hassan.
  - Fixed unnecessary watchdog executions in e1000 drivers (thanks to
    Olav Zarges).
  - Fixed missing protection for a `spin_lock_irqrestore()` call in e1000
    drivers from 2.6.20 to 2.6.24 (thanks to Olav Zarges).
- Removed the "bus validation" routines. Slave scanning is now done any time
  the bus topology changes, even during realtime operation. Because of this,
  the `bus_tainted` flag was deprecated and removed.
- Slave configuration is not done during `ecrt_master_activate()` any more,
  but later during realtime operation. The state of the configuration can be
  queried via the `ecrt_domain_state()` and `ecrt_slave_config_state()`
  functions.
- Added support for slaves that do not support the LRW datagram type. Separate
  domains have to be used for inputs and output.
- CoE implementation:
  - Use expedites transfer type for SDOs <= 4 byte (thanks to J. Mohre).
  - Allow gaps in PDO mapping (thanks to R. Roesch).
  - Added some transfer timeouts.
  - Asynchronous handling of Emergency requests.
  - Bug fixes.
- Sync managers are disabled, if the size is zero.
- Renamed `ec_master` module parameters main and backup to `main_devices` and
  `backup_devices` to avoid warnings of some compilers.
- List end evaluate CoE detail flags from general category.
- Added `MODPROBE_FLAGS` variable in start script and sysconfig file.
- Implemented missing datagram types.
- Changed all occurrences of 'EEPROM' to 'SII'
- Allow multiple sync manager categories in SII.

## Version 1.3.2

- New feature: Read dynamic PDO mapping from SDO dictionary.
- Implemented SII writing workaround for some broken slaves.
- Improved handling for spontaneous AL state changes.
- Master takes mailbox sync manager configurations from EEPROM words
  0x0018-0x001b, if no sync manager configurations are provided.
- Calculate checksum when writing EEPROM or alias address.
- Fixed source MAC address setting bug.
- Removed config.kbuild and replaced Kbuild files by Kbuild.in files.

## Version 1.3.1

- Improved EoE handling: Avoided skipping of datagrams and release lock
  while processing.
- Added some statistics to the datagram structure.
- Master state machine clears all station addresses with a broadcast datagram
  before setting them.
- Added `--enable-eoe` conditional.
- Minor extensions of the master info file.
- Improved handling of unexpected working counters.
- Create network interfaces for EoE devices with alias as eoeXaY.
- Fixed problems on big-endian systems.
- Added documentation on how to set up an EoE network.

## Version 1.3.0

- Added Intel PRO/1000 Gigabit Ethernet driver (e1000).
- Added testing version of Intel PRO/100 Ethernet driver (e100).
- Added testing version of NVIDIA nForce Ethernet driver (forcedeth).
- Removed `ec_eoeif_count` master module parameter. EoE handlers are created
  dynamically instead.
- Added "main" and "backup" parameters to master module to hand over the
  MAC addresses of the devices to wait for. This made the `ec_device_index`
  parameter of the Ethernet drivers obsolete. The broadcast MAC address means,
  that the master accepts the first device offered by any Ethernet driver.
- Changed format of sysconfig file and accordingly adjusted functionality
  of the init script to handle the above MAC address lists.
- Realtime interface changes:
  - `ecrt_master_run()` became obsolete, because the master state machine is
    now run in process context.
  - Parameter changes in PDO registration functions
    `ecrt_domain_register_pdo()` and `ecrt_register_pdo_range()`: Replaced
    `slave_address`, vendor ID and product code arguments with a slave
    pointer, which has to be obtained with a prior call to
    `ecrt_master_get_slave()`.
  - `ecrt_master_get_slave()` got additional parameters to check for vendor ID
    and product code.
  - Removed addressing scheme "X:Y" for `ecrt_master_get_slave()`.
  - Added `ecrt_master_get_slave_by_pos()` to avoid the string handling of
    `ecrt_master_get_slave()`.
  - Added `ecrt_master_get_status()` to get status information about the bus.
  - Added functions to set up an alternative PDO mapping for a slave, i. e.
    `ec_slave_pdo_mapping_clear()`, `ec_slave_pdo_mapping_add()` and
    `ec_slave_pdo_mapping()`.
- Device interface changes:
  - Replaced `ecdev_register()` and `ecdev_unregister()` with `ecdev_offer()`
    and `ecdev_withdraw()`, respectively. The device modules now offer all
    their devices to the master. The master then decides, which ones to
    register.
  - Replaced `ecdev_link_state()` with `ecdev_set_link()`; added
    `ecdev_get_link()`.
- All EEPROM write operations from user space are now blocking until
  writing has finished. Appropriate error codes are returned.
- Implemented setting of the "Secondary slave address" (alias) via sysfs.
- Implemented SDO reading in operation mode via sysfs.
- Removed annoying `eeprom_write_enable` file. EEPROM writing always enabled.
- Slave configuration is now done exclusively from the master thread. Removed
  `ec_master_sync_io()`. Userspace threads are now waiting for events in the
  state machine.
- Master state machine scheduled with timeout if idle, otherwise is executed
  as fast as possible (with `schedule()`).
- Added dummy module for simulation purposes.
- Limited infinite EEPROM reading, if 0xffff limiter word is missing.
- Init script works now properly on non-SUSE distros (no rc.status dependency
  any more).
- Removed EtherCAT line comments from 8139too drivers.

## Version 1.2.0

- Several fixes of bugs and stability issues. Master should now run fine
  with kernels 2.6.17 to 2.6.19.
- Realtime interface changes:
  - Re-introduced `ecrt_domain_queue()` to allow datagram queuing apart
    from datagram processing. The queuing of a domain's datagrams is not
    done in `ecrt_domain_process()` any more!
  - Removed `ecrt_master_deactivate()`. Its functionality was moved into
    `ecrt_master_release()`.
  - Removed `ecrt_master_prepare()`. Its functionality was moved into
    `ecrt_master_activate()`.
  - Renamed `ecdev_start()` and `ecdev_stop()` to `ecdev_open()` and
    `ecdev_close()`. These two functions now take a pointer to `ec_device_t`
    as their arguments.
  - The `data_ptr` parameter of `ecrt_domain_register_pdo()`,
    `ecrt_domain_register_pdo_list()` and `ecrt_domain_register_pdo_range()`
    may not be NULL any more.
  - Removed `ecrt_slave_pdo_size()`. This function was deprecated long before.
  - Introduced `ECRT_VERSION_MAGIC` macro and `ecrt_version_magic()` function.
- Device interface changes:
  - `ec_isr_t` was replaced by `ec_pollfunc_t`, the device driver has to
    supply a poll function to call its ISR. This was introduced because some
    network drivers' interrupt functions have different arguments.
- State machines now try to re-send datagrams on datagram timeout.
- New option `-c` of the `lsec` script, displays slave current consumptions and
  remaining current.
- Added frame counter in master info file.

## Version 1.1.1

- State change FSM: Clearing of sync managers before PREOP.
- Added `modules_install` make target.
- Device modules for kernel 2.6.17.
- SDO configurations available in Sysfs.
- FMMU configurations cleared when going to INIT.
- Slave-specific logs only at debug level 1 (for large buses).
- Slave flags (error, online) available in Sysfs.
- Acknowledging of spontaneous state changes in master FSMs.
- `ecrt_master_deactivate()` deprecated.
- Persistent slave lists. Slave structures are only regenerated on topology
  change in IDLE mode.
- SDO reading via Sysfs.
- Added `ecrt_domain_register_pdo_range()`
- Fetching of SDO dictionary.
- Better timing behaviour when starting up under high CPU load.
- Applied Autotools.
- Improved output of `lsec`.
- SDO download state machine.

## Version 1.1

- Improved realtime interface.

vim: spelllang=en spell tw=78
