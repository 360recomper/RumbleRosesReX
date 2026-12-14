param([Parameter(Mandatory)][string]$FeedRoot)
$ErrorActionPreference='Stop'
$text=Get-Content "$FeedRoot/host/dlss5-feed-host64.cpp" -Raw
if ($text -match 'fence_out->Signal\(fm.n\)') {throw "Failed evaluation can signal success"}
foreach ($pattern in 'GetNamedPipeClientProcessId','GetAdapterLuid','if \(FAILED\(h.queue->Wait','if \(FAILED\(h.queue->Signal\(h.fence_out','fence_out->Signal\(UINT64_MAX\)','if \(!EndCommands\(\)\)') {
  if ($text -notmatch $pattern) {throw "Missing contract $pattern"}
}
if (!$text.Contains("EnumAdapterByLuid") -or !$text.Contains("create_device(adapter,") -or
    !$text.Contains("--luid")) { throw 'Host must create its device on the game adapter' }
$ipc=Get-Content "$FeedRoot/src/feed_ipc.h" -Raw
if ($ipc -notmatch 'FEED_IPC_VERSION\s+0x5252000C') { throw 'Stock version accepted' }
if (!$ipc.Contains('RRXXTuning tuning;') -or !$text.Contains('RRXXTuneV1') -or
    !$text.Contains('!tune(&fm.tuning)')) { throw 'Missing live tuning contract' }
'Host source contract OK'
