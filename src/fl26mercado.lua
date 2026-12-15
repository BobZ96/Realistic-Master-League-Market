local m = {}
local NIVEL = 8
local P18_NACIONALIDADE = true
local GEO = true
local GANCHO_C = false
local P1_ELENCO = 30
local RENOVA = 1

local JOGADOR = 1

local COTA = { [1] = "@LOCAL_41915087_5@", [4] = "1828303840", [6] = "243c485460", [8] = "3050607080",
               [12] = "487890a8c0", [16] = "60a0c0e0ff" }
local patches = {
  {va = 0x1427fa4cd, old = "0002" .. COTA[1], new = "0002" .. COTA[NIVEL], why = "fila 3 (classes 0-2): cota/dia x" .. NIVEL},
}
if P18_NACIONALIDADE then
  patches[#patches + 1] = {va = 0x140fb3b1d, old = "@LOCAL_16462109_7@", new = "@LOCAL_16463438_7@",
                           why = "processo 18: conta o elenco pela nacionalidade (word rec+0x144)"}
end

if P1_ELENCO then
  patches[#patches + 1] = {va = 0x140fb2880, old = "@LOCAL_16457344_27@",
                           new = string.format("83fa%02x7315b81200000039d077038d4201c64118012bc2894150c3", P1_ELENCO),
                           why = "processo 1: 1 vaga com elenco 18-" .. (P1_ELENCO - 1) .. ", 18 - n abaixo de 18 (exe)"}
end

local M3 = 0
local function unhex(s) return (s:gsub("%x%x", function(h) return string.char(tonumber(h, 16)) end)) end
local function tohex(s) return (s:gsub(".", function(c) return string.format("%02x", c:byte()) end)) end

local drenos, ticks = {}, 0
local function drenar(fn, buf)
  local n = tonumber(fn(buf, 4095))
  if n > 0 then for line in ffi.string(buf, n):gmatch("[^\n]+") do log(line) end end
end

local function load_dll(path)
  local n = ffi.C.fl26mercado_MultiByteToWideChar(65001, 0, path, -1, nil, 0)
  if n > 0 then
    local w = ffi.new("uint16_t[?]", n)
    ffi.C.fl26mercado_MultiByteToWideChar(65001, 0, path, -1, w, n)
    local h = ffi.C.fl26mercado_LoadLibraryW(w)
    if h ~= nil then return h end
  end
  return ffi.C.fl26mercado_LoadLibraryA(path)
end

local function instala_dll(ctx)
  local flags = (GEO and 1 or 0) + (GANCHO_C and 2 or 0)
  if flags == 0 then return end
  if ffi == nil then log("fl26mercado: ffi global ausente (luajit.ext.enabled = 1): sem o DLL"); return end
  ffi.cdef([[
    void* fl26mercado_LoadLibraryA(const char*) __asm__("LoadLibraryA");
    void* fl26mercado_LoadLibraryW(const uint16_t*) __asm__("LoadLibraryW");
    int   fl26mercado_MultiByteToWideChar(unsigned int, unsigned long, const char*, int, uint16_t*, int) __asm__("MultiByteToWideChar");
    void* fl26mercado_GetProcAddress(void*, const char*) __asm__("GetProcAddress");
    void* fl26mercado_GetModuleHandleA(const char*) __asm__("GetModuleHandleA");
    unsigned long fl26mercado_GetLastError(void) __asm__("GetLastError");
    typedef int (*fl26_mercado_install_t)(uint64_t, int, const char*);
    typedef int (*fl26_mercado_log_t)(char*, int);
    typedef int (*fl26_mercado_m3_t)(void);
  ]])
  local sep = string.char(92)
  local dir = ctx.sider_dir:gsub("[/" .. sep .. "]+$", "") .. sep .. "modules" .. sep
  local h = load_dll(dir .. "fl26mercado.dll")
  if h == nil then
    log(string.format("fl26mercado: LoadLibrary falhou (err %d): %sfl26mercado.dll", tonumber(ffi.C.fl26mercado_GetLastError()), dir)); return
  end
  local pi = ffi.C.fl26mercado_GetProcAddress(h, "fl26_mercado_install")
  local pl = ffi.C.fl26mercado_GetProcAddress(h, "fl26_mercado_log")
  if pi == nil or pl == nil then log("fl26mercado: GetProcAddress falhou"); return end
  local base = ffi.cast("uint64_t", ffi.C.fl26mercado_GetModuleHandleA(nil))
  local status = tonumber(ffi.cast("fl26_mercado_install_t", pi)(base, flags, dir .. "fl26mercado_geo.tsv"))
  local buf, fn = ffi.new("char[4096]"), ffi.cast("fl26_mercado_log_t", pl)
  drenar(fn, buf); drenos[#drenos + 1] = {fn, buf}
  if status ~= 0 then log(string.format("fl26mercado: DLL nao instalado (%d)", status)) end
  local pm = ffi.C.fl26mercado_GetProcAddress(h, "fl26_mercado_m3")
  if status == 0 and pm ~= nil then M3 = tonumber(ffi.cast("fl26_mercado_m3_t", pm)()) end
end

local FORCA_MIN_VA, FORCA_MIN_EXE = 0x1427f5a80, "@LOCAL_41896064_10@"
local function aplica_m3()
  local cur = memory.read(FORCA_MIN_VA, 10)
  if cur == nil then log("fl26mercado: M3 ABORTADO, leitura de 0x1427f5a80 falhou"); return end
  local resto = FORCA_MIN_EXE:sub(7)
  local gravado = cur:sub(4) == unhex(resto) and cur:byte(1) == cur:byte(2) and cur:byte(2) == cur:byte(3)
                  and cur:byte(1) >= 40 and cur:byte(1) < 60
  if M3 > 0 then
    local novo = string.format("%02x%02x%02x", M3, M3, M3) .. resto
    if cur == unhex(novo) then log("fl26mercado: M3 FORCA_MIN classes 0-2 ja em " .. M3); return end
    if cur ~= unhex(FORCA_MIN_EXE) and not gravado then
      log(string.format("fl26mercado: M3 ABORTADO, 0x1427f5a80 tem %s e o esperado era %s. Nada foi gravado.", tohex(cur), FORCA_MIN_EXE)); return
    end
    memory.write(FORCA_MIN_VA, unhex(novo))
    local ok = memory.read(FORCA_MIN_VA, 10) == unhex(novo)
    log(string.format("fl26mercado: 0x1427f5a80 %s -> %s %s  M3 FORCA_MIN classes 0-2 = %d (MERC-OFERTA-01)", tohex(cur), novo, ok and "ok" or "FALHOU", M3))
  elseif gravado then
    memory.write(FORCA_MIN_VA, unhex(FORCA_MIN_EXE))
    log(string.format("fl26mercado: 0x1427f5a80 %s -> %s  M3 desligado: FORCA_MIN do exe restaurada", tohex(cur), FORCA_MIN_EXE))
  end
end

local function instala_renova(ctx)
  if RENOVA == nil then return end
  if ffi == nil then log("fl26mercado: ffi global ausente: sem o fl26renova.dll"); return end
  ffi.cdef([[
    void* fl26renova_LoadLibraryW(const uint16_t*) __asm__("LoadLibraryW");
    int   fl26renova_MultiByteToWideChar(unsigned int, unsigned long, const char*, int, uint16_t*, int) __asm__("MultiByteToWideChar");
    void* fl26renova_GetProcAddress(void*, const char*) __asm__("GetProcAddress");
    void* fl26renova_GetModuleHandleA(const char*) __asm__("GetModuleHandleA");
    unsigned long fl26renova_GetLastError(void) __asm__("GetLastError");
    typedef int (*fl26_renova_install_t)(uint64_t, int, const char*);
    typedef int (*fl26_renova_log_t)(char*, int);
  ]])
  local sep = string.char(92)
  local raiz = ctx.sider_dir:gsub("[/" .. sep .. "]+$", "")
  local path = raiz .. sep .. "modules" .. sep .. "fl26renova.dll"
  local n = ffi.C.fl26renova_MultiByteToWideChar(65001, 0, path, -1, nil, 0)
  local w = ffi.new("uint16_t[?]", n > 0 and n or 1)
  if n > 0 then ffi.C.fl26renova_MultiByteToWideChar(65001, 0, path, -1, w, n) end
  local h = n > 0 and ffi.C.fl26renova_LoadLibraryW(w) or nil
  if h == nil then log(string.format("fl26mercado: LoadLibrary falhou (err %d): %s", tonumber(ffi.C.fl26renova_GetLastError()), path)); return end
  local pi = ffi.C.fl26renova_GetProcAddress(h, "fl26_renova_install")
  local pl = ffi.C.fl26renova_GetProcAddress(h, "fl26_renova_log")
  if pi == nil or pl == nil then log("fl26mercado: fl26renova.dll sem as exportacoes"); return end
  local base = ffi.cast("uint64_t", ffi.C.fl26renova_GetModuleHandleA(nil))
  local status = tonumber(ffi.cast("fl26_renova_install_t", pi)(base, RENOVA, raiz .. sep .. "fl26renova.tsv"))
  local buf = ffi.new("char[4096]")
  ffi.cast("fl26_renova_log_t", pl)(buf, 4096)
  for line in ffi.string(buf):gmatch("[^\n]+") do log(line) end
  if status ~= 0 then log(string.format("fl26mercado: fl26renova.dll nao instalado (%d)", status)) end
end

local function instala_jogador(ctx)
  if JOGADOR == nil then return end
  if ffi == nil then log("fl26mercado: ffi global ausente: sem o fl26jogador.dll"); return end
  ffi.cdef([[
    void* fl26jogador_LoadLibraryW(const uint16_t*) __asm__("LoadLibraryW");
    int   fl26jogador_MultiByteToWideChar(unsigned int, unsigned long, const char*, int, uint16_t*, int) __asm__("MultiByteToWideChar");
    void* fl26jogador_GetProcAddress(void*, const char*) __asm__("GetProcAddress");
    void* fl26jogador_GetModuleHandleA(const char*) __asm__("GetModuleHandleA");
    unsigned long fl26jogador_GetLastError(void) __asm__("GetLastError");
    typedef int (*fl26_jogador_install_t)(uint64_t, int, const char*, const char*);
    typedef int (*fl26_jogador_log_t)(char*, int);
  ]])
  local sep = string.char(92)
  local raiz = ctx.sider_dir:gsub("[/" .. sep .. "]+$", "")
  local dir = raiz .. sep .. "modules" .. sep
  local path = dir .. "fl26jogador.dll"
  local n = ffi.C.fl26jogador_MultiByteToWideChar(65001, 0, path, -1, nil, 0)
  local w = ffi.new("uint16_t[?]", n > 0 and n or 1)
  if n > 0 then ffi.C.fl26jogador_MultiByteToWideChar(65001, 0, path, -1, w, n) end
  local h = n > 0 and ffi.C.fl26jogador_LoadLibraryW(w) or nil
  if h == nil then log(string.format("fl26mercado: LoadLibrary falhou (err %d): %s", tonumber(ffi.C.fl26jogador_GetLastError()), path)); return end
  local pi = ffi.C.fl26jogador_GetProcAddress(h, "fl26_jogador_install")
  local pl = ffi.C.fl26jogador_GetProcAddress(h, "fl26_jogador_log")
  if pi == nil or pl == nil then log("fl26mercado: fl26jogador.dll sem as exportacoes"); return end
  local base = ffi.cast("uint64_t", ffi.C.fl26jogador_GetModuleHandleA(nil))
  local status = tonumber(ffi.cast("fl26_jogador_install_t", pi)(base, JOGADOR, dir .. "fl26tecnicos_ligas.tsv", raiz .. sep .. "fl26jogador.tsv"))
  local buf = ffi.new("char[4096]")
  ffi.cast("fl26_jogador_log_t", pl)(buf, 4096)
  for line in ffi.string(buf):gmatch("[^\n]+") do log(line) end
  if status ~= 0 then log(string.format("fl26mercado: fl26jogador.dll nao instalado (%d)", status)) end
end

function m.make_key(ctx, filename)
  ticks = ticks + 1
  if ticks % 64 == 0 then for _, d in ipairs(drenos) do drenar(d[1], d[2]) end end
  return nil
end

function m.init(ctx)
  instala_dll(ctx)
  aplica_m3()
  instala_renova(ctx)
  instala_jogador(ctx)
  if #drenos > 0 then ctx.register("livecpk_make_key", m.make_key) end
  for _, p in ipairs(patches) do
    local cur = memory.read(p.va, #p.old / 2)
    if cur ~= unhex(p.old) then
      log(string.format("fl26mercado: ABORTADO, 0x%x tem %s e o esperado era %s [%s]. Nada foi gravado.",
                        p.va, tohex(cur or ""), p.old, p.why))
      return
    end
  end
  for _, p in ipairs(patches) do
    memory.write(p.va, unhex(p.new))
    local ok = memory.read(p.va, #p.new / 2) == unhex(p.new)
    log(string.format("fl26mercado: 0x%x %s -> %s %s  %s", p.va, p.old, p.new, ok and "ok" or "FALHOU", p.why))
  end
end

return m
