local m = {}
local FLAGS = 7

local dll_log, dll_stats, logbuf, statbuf
local ticks = 0

local function drain()
  if not dll_log then return end
  local n = tonumber(dll_log(logbuf, 8192))
  if n > 0 then
    for line in ffi.string(logbuf, n):gmatch("[^\n]+") do log("fl26tecnicos: " .. line) end
  end
end

function m.make_key(ctx, filename)
  ticks = ticks + 1
  if ticks % 64 == 0 then drain() end
  return nil
end

function m.overlay_on(ctx)
  drain()
  if not dll_stats then return "fl26tecnicos: not installed" end
  dll_stats(statbuf)
  local s = function(i) return tonumber(statbuf[i]) end
  return string.format("fl26tecnicos  windows %d, contracts %d, last %d ms\n"
                       .. "sacked %d: unemployed hired %d, from below %d, swaps %d, rings %d, not sacked %d\n"
                       .. "unemployed now %d (+%d from Coach.bin); native generator runs %d",
                       s(0), s(11), s(9), s(1), s(2), s(3), s(4), s(5), s(6), s(10), s(7), s(8))
end

function m.init(ctx)
  if ffi == nil then log("fl26tecnicos: global ffi is nil -- set luajit.ext.enabled = 1"); return end
  ffi.cdef([[
    void* fl26tec_LoadLibraryW(const uint16_t*) __asm__("LoadLibraryW");
    void* fl26tec_GetProcAddress(void*, const char*) __asm__("GetProcAddress");
    void* fl26tec_GetModuleHandleA(const char*) __asm__("GetModuleHandleA");
    unsigned long fl26tec_GetLastError(void) __asm__("GetLastError");
    int   fl26tec_MultiByteToWideChar(unsigned int, unsigned long, const char*, int, uint16_t*, int) __asm__("MultiByteToWideChar");
    typedef int  (*fl26tec_install_t)(uint64_t, int, const uint16_t*);
    typedef int  (*fl26tec_log_t)(char*, int);
    typedef void (*fl26tec_stats_t)(uint32_t*);
  ]])
  local function wide(s)
    local n = ffi.C.fl26tec_MultiByteToWideChar(65001, 0, s, -1, nil, 0)
    if n <= 0 then return nil end
    local w = ffi.new("uint16_t[?]", n)
    ffi.C.fl26tec_MultiByteToWideChar(65001, 0, s, -1, w, n)
    return w
  end
  local sep = string.char(92)
  local dir = ctx.sider_dir:gsub("[/" .. sep .. "]+$", "") .. sep .. "modules"
  local wdir, wdll = wide(dir), wide(dir .. sep .. "fl26tecnicos.dll")
  local h = wdll and ffi.C.fl26tec_LoadLibraryW(wdll)
  if h == nil then
    log(string.format("fl26tecnicos: LoadLibraryW failed (err %d): %s", tonumber(ffi.C.fl26tec_GetLastError()), dir)); return
  end
  local pi = ffi.C.fl26tec_GetProcAddress(h, "fl26_tec_install")
  local pl = ffi.C.fl26tec_GetProcAddress(h, "fl26_tec_log")
  local ps = ffi.C.fl26tec_GetProcAddress(h, "fl26_tec_stats")
  if pi == nil or pl == nil or ps == nil then log("fl26tecnicos: GetProcAddress failed"); return end
  dll_log = ffi.cast("fl26tec_log_t", pl)
  dll_stats = ffi.cast("fl26tec_stats_t", ps)
  logbuf, statbuf = ffi.new("char[8192]"), ffi.new("uint32_t[12]")
  local base = ffi.cast("uint64_t", ffi.C.fl26tec_GetModuleHandleA(nil))
  local status = tonumber(ffi.cast("fl26tec_install_t", pi)(base, FLAGS, wdir))
  drain()
  if status ~= 0 then log("fl26tecnicos: not installed (status " .. status .. "): the native generator runs"); return end
  ctx.register("livecpk_make_key", m.make_key)
  ctx.register("overlay_on", m.overlay_on)
end

return m
