local VALOR = 1

local m = { version = "1.0" }
local dll_log, dll_stats, logbuf, statbuf
local ticks = 0

local function drain(reason)
  if not dll_log then return end
  local n = tonumber(dll_log(logbuf, 4096))
  if n > 0 then
    for line in ffi.string(logbuf, n):gmatch("[^\n]+") do log(line) end
  end
  if reason then
    dll_stats(statbuf)
    log(string.format("fl26valor: %s -- valores %d, nativos %d, com P8 %d, com reputacao %d, com estado P5 %d, livres %d", reason,
                      tonumber(statbuf[0]), tonumber(statbuf[1]), tonumber(statbuf[2]), tonumber(statbuf[3]), tonumber(statbuf[4]),
                      tonumber(statbuf[5])))
  end
end

function m.make_key(ctx, filename)
  ticks = ticks + 1
  if ticks % 64 == 0 then drain(nil) end
  return nil
end

function m.key_down(ctx, vkey)
  if vkey == 0x79 then drain("F10") end
end

function m.init(ctx)
  if VALOR ~= 1 then log("fl26valor: VALOR = " .. tostring(VALOR) .. " -- valor de mercado nativo"); return end
  if ffi == nil then log("fl26valor: global ffi is nil -- set luajit.ext.enabled = 1"); return end
  ffi.cdef([[
    void* fl26valor_LoadLibraryW(const uint16_t*) __asm__("LoadLibraryW");
    int   fl26valor_MultiByteToWideChar(unsigned int, unsigned long, const char*, int, uint16_t*, int) __asm__("MultiByteToWideChar");
    void* fl26valor_GetProcAddress(void*, const char*) __asm__("GetProcAddress");
    void* fl26valor_GetModuleHandleA(const char*) __asm__("GetModuleHandleA");
    unsigned long fl26valor_GetLastError(void) __asm__("GetLastError");
    typedef int  (*fl26_valor_install_t)(uint64_t, int, const char*);
    typedef int  (*fl26_valor_log_t)(char*, int);
    typedef void (*fl26_valor_stats_t)(int64_t*);
  ]])
  local sep = string.char(92)
  local dir = ctx.sider_dir:gsub("[/" .. sep .. "]+$", "") .. sep .. "modules" .. sep
  local path = dir .. "fl26valor.dll"
  local n = ffi.C.fl26valor_MultiByteToWideChar(65001, 0, path, -1, nil, 0)
  local h = nil
  if n > 0 then
    local w = ffi.new("uint16_t[?]", n)
    ffi.C.fl26valor_MultiByteToWideChar(65001, 0, path, -1, w, n)
    h = ffi.C.fl26valor_LoadLibraryW(w)
  end
  if h == nil then
    log(string.format("fl26valor: LoadLibraryW falhou (err %d) -- valor nativo, jogo intocado", tonumber(ffi.C.fl26valor_GetLastError()))); return
  end
  local pi = ffi.C.fl26valor_GetProcAddress(h, "fl26_valor_install")
  local pl = ffi.C.fl26valor_GetProcAddress(h, "fl26_valor_log")
  local ps = ffi.C.fl26valor_GetProcAddress(h, "fl26_valor_stats")
  if pi == nil or pl == nil or ps == nil then log("fl26valor: GetProcAddress falhou -- valor nativo"); return end
  dll_log = ffi.cast("fl26_valor_log_t", pl)
  dll_stats = ffi.cast("fl26_valor_stats_t", ps)
  logbuf, statbuf = ffi.new("char[4096]"), ffi.new("int64_t[6]")
  local base = ffi.cast("uint64_t", ffi.C.fl26valor_GetModuleHandleA(nil))
  local st = tonumber(ffi.cast("fl26_valor_install_t", pi)(base, 1, dir .. "fl26valor_clubes.tsv"))
  drain(nil)
  log("fl26valor: install = " .. st .. (st == 0 and " (ligado)" or " (valor nativo)"))
  ctx.register("key_down", m.key_down)
  ctx.register("livecpk_make_key", m.make_key)
end

return m
