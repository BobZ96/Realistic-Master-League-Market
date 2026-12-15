local m = { version = "2.0" }

local dll_log, dll_stats, logbuf, statbuf
local ticks = 0

local function drain(reason)
  if not dll_log then return end
  local n = tonumber(dll_log(logbuf, 8192))
  if n > 0 then
    for line in ffi.string(logbuf, n):gmatch("[^\n]+") do log(line) end
  end
  if reason then
    dll_stats(statbuf)
    log(string.format("fl26economia: %s -- fechamentos %d, clubes da IA %d, ultimo fechamento %d us, estados lidos do arquivo %d",
                      reason, tonumber(statbuf[0]), tonumber(statbuf[1]), tonumber(statbuf[2]), tonumber(statbuf[3])))
  end
end

function m.make_key(ctx, filename)
  ticks = ticks + 1
  if ticks % 32 == 0 then drain(nil) end
  return nil
end

function m.key_down(ctx, vkey)
  if vkey == 0x79 then drain("F10") end
end

local function load_dll(path)
  local n = ffi.C.fl26economia_MultiByteToWideChar(65001, 0, path, -1, nil, 0)
  if n > 0 then
    local w = ffi.new("uint16_t[?]", n)
    ffi.C.fl26economia_MultiByteToWideChar(65001, 0, path, -1, w, n)
    local h = ffi.C.fl26economia_LoadLibraryW(w)
    if h ~= nil then return h end
  end
  return nil
end

local function read_table(path)
  local f = io.open(path, "r")
  if not f then return nil end
  local divs, migrar, p8, livro, fin, migra = {}, 0, 1, 1, 0, 0
  local opc = { saldo = 0, mesada_janela = 0, rx = 0, rp = 0, retrato = 0, dinamica = 0, titulo_liga = 100, porte_passo = 100,
               k_dinamico = 1, isobe = 4, idesce = 12, comps = {}, troca = 0, porte_simetrico = 0, ralvo = 0, rphi = 0, rcol = 0,
               credito = 0, folga_orc = 0, piso_inicial = 0, rep_pronto = 0, diario = 0, diario_cobra = 0 }
  for line in f:lines() do
    local a, b, c, d = line:match("^div%s+(%d+)%s+(%d+)%s+(%d+)%s+(%d+)")
    if a then
      divs[#divs + 1] = { tonumber(a), tonumber(b), tonumber(c), tonumber(d) }
    else
      local mg = line:match("^migrar%s+(%d)")
      if mg then migrar = tonumber(mg) end
      local p = line:match("^p8%s+(%d)")
      if p then p8 = tonumber(p) end
      local l = line:match("^livro%s+(%d)")
      if l then livro = tonumber(l) end
      local fn = line:match("^fin%s+(%d)")
      if fn then fin = tonumber(fn) end
      local mi = line:match("^migra%s+(%d)")
      if mi then migra = tonumber(mi) end
      local k, v = line:match("^(%a[%a_]*)%s+(%d+)")
      if k and opc[k] then opc[k] = tonumber(v) end
      local rx, rp = line:match("^reserva%s+(%d+)%s+(%d+)")
      if rx then opc.rx, opc.rp = tonumber(rx), tonumber(rp) end
      local ra, rf, rc = line:match("^reinveste%s+(%d+)%s+(%d+)%s*(%d*)")
      if ra then opc.ralvo, opc.rphi, opc.rcol = tonumber(ra), tonumber(rf), tonumber(rc) or 0 end
      local is, id = line:match("^inercia%s+(%d+)%s+(%d+)")
      if is then opc.isobe, opc.idesce = tonumber(is), tonumber(id) end
      local c1, c2, c3, c4 = line:match("^comp%s+(%d+)%s+(%d+)%s+(%d+)%s+(%d+)")
      if c1 then opc.comps[#opc.comps + 1] = { tonumber(c1), tonumber(c2), tonumber(c3), tonumber(c4) } end
    end
  end
  f:close()
  return divs, migrar, p8, livro, fin, migra, opc
end

local PERFIL = { PROPRIO = 0, ESTADO = 1, BILIONARIO = 2, EMPRESA = 3, GRUPO = 4, SAF = 5, IMPLICITO = 6 }
local function read_inicial(path)
  local f = io.open(path, "r")
  if not f then return nil end
  local v = {}
  for line in f:lines() do
    local t, p, r, i, d = line:match("^(%d+)	(%u+)	(%d+)	(%d+)	(%d+)")
    if t then
      v[#v + 1] = tonumber(t); v[#v + 1] = PERFIL[p] or 0; v[#v + 1] = tonumber(r); v[#v + 1] = tonumber(i); v[#v + 1] = tonumber(d)
    end
  end
  f:close()
  return v
end

local function read_verbas(path)
  local f = io.open(path, "r")
  if not f then return nil end
  local v = {}
  for line in f:lines() do
    local a, b, c = line:match("^(%d+)	(%d+)	(%d+)")
    if a then v[#v + 1] = tonumber(a); v[#v + 1] = tonumber(b); v[#v + 1] = tonumber(c) end
  end
  f:close()
  return v
end

function m.init(ctx)
  if ffi == nil then log("fl26economia: global ffi is nil -- set luajit.ext.enabled = 1"); return end
  ffi.cdef([[
    void* fl26economia_LoadLibraryW(const uint16_t*) __asm__("LoadLibraryW");
    int   fl26economia_MultiByteToWideChar(unsigned int, unsigned long, const char*, int, uint16_t*, int) __asm__("MultiByteToWideChar");
    void* fl26economia_GetProcAddress(void*, const char*) __asm__("GetProcAddress");
    void* fl26economia_GetModuleHandleA(const char*) __asm__("GetModuleHandleA");
    unsigned long fl26economia_GetLastError(void) __asm__("GetLastError");
    typedef int  (*fl26_economia_install_t)(uint64_t, const uint32_t*, int, int);
    typedef int  (*fl26_economia_log_t)(char*, int);
    typedef void (*fl26_economia_stats_t)(uint32_t*);
    typedef void (*fl26_economia_config_t)(const char*, int);
    typedef void (*fl26_economia_livro_renov_t)(int);
    typedef void (*fl26_economia_fin_t)(int);
    typedef void (*fl26_economia_opcoes_t)(int, int);
    typedef void (*fl26_economia_reserva_t)(int, int);
    typedef void (*fl26_economia_retrato_t)(int);
    typedef int  (*fl26_economia_verbas_t)(const uint32_t*, int);
    typedef void (*fl26_economia_dinamica_t)(const int32_t*, int);
    typedef int  (*fl26_economia_comp_t)(const int32_t*, int);
    typedef int  (*fl26_economia_inicial_t)(const int32_t*, int);
    typedef int  (*fl26_economia_diario_t)(int, int, const char*);
  ]])
  local sep = string.char(92)
  local dir = ctx.sider_dir:gsub("[/" .. sep .. "]+$", "") .. sep .. "modules" .. sep
  local divs, migrar, p8, livro, fin, migra, opc = read_table(dir .. "fl26economia.txt")
  if not divs or #divs == 0 then log("fl26economia: sem modules\\fl26economia.txt -- camada desligada, jogo intocado"); return end
  local h = load_dll(dir .. "fl26economia.dll")
  if h == nil then
    log(string.format("fl26economia: LoadLibraryW falhou (err %d) -- camada desligada, jogo intocado",
                      tonumber(ffi.C.fl26economia_GetLastError()))); return
  end
  local pi = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_install")
  local pl = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_log")
  local ps = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_stats")
  if pi == nil or pl == nil or ps == nil then log("fl26economia: GetProcAddress falhou -- camada desligada"); return end
  dll_log = ffi.cast("fl26_economia_log_t", pl)
  dll_stats = ffi.cast("fl26_economia_stats_t", ps)
  logbuf, statbuf = ffi.new("char[8192]"), ffi.new("uint32_t[4]")
  local arr = ffi.new("uint32_t[?]", 4 * #divs)
  for i, d in ipairs(divs) do for k = 1, 4 do arr[4 * (i - 1) + k - 1] = d[k] end end
  local base = ffi.cast("uint64_t", ffi.C.fl26economia_GetModuleHandleA(nil))
  local st = tonumber(ffi.cast("fl26_economia_install_t", pi)(base, arr, #divs, migrar))
  local pc = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_config")
  if st == 0 and pc ~= nil then
    local root = ctx.sider_dir:gsub("[/" .. sep .. "]+$", "") .. sep
    ffi.cast("fl26_economia_config_t", pc)(livro >= 1 and (root .. "fl26economia_transacoes.tsv") or "", p8)
    local pr = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_livro_renov")
    if pr ~= nil then ffi.cast("fl26_economia_livro_renov_t", pr)(livro == 2 and 0 or 1) end
    local pf = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_fin")
    if pf ~= nil then ffi.cast("fl26_economia_fin_t", pf)(fin) elseif fin > 0 then log("fl26economia: fin " .. fin .. " pedido, DLL sem fl26_economia_fin: ignorado") end
    local po = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_opcoes")
    if po ~= nil then ffi.cast("fl26_economia_opcoes_t", po)(opc.saldo, opc.mesada_janela)
    elseif opc.saldo + opc.mesada_janela > 0 then log("fl26economia: saldo/mesada_janela pedidos, DLL sem fl26_economia_opcoes: ignorado") end
    local prs = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_reserva")
    if prs ~= nil then ffi.cast("fl26_economia_reserva_t", prs)(opc.rx, opc.rp)
    elseif opc.rx * opc.rp > 0 then log("fl26economia: reserva pedida, DLL sem fl26_economia_reserva: ignorado") end
    local prt = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_retrato")
    if prt ~= nil then ffi.cast("fl26_economia_retrato_t", prt)(opc.retrato) end
    local pdn = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_dinamica")
    if pdn ~= nil and fin >= 1 then
      local o = ffi.new("int32_t[15]", { opc.dinamica, opc.isobe, opc.idesce, opc.titulo_liga, opc.porte_passo, opc.k_dinamico,
                                         opc.troca, opc.porte_simetrico, opc.ralvo, opc.rphi, opc.rcol,
                                         opc.credito, opc.folga_orc, opc.piso_inicial, opc.rep_pronto })
      ffi.cast("fl26_economia_dinamica_t", pdn)(o, 15)
      local nc = 0
      local pcp = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_comp")
      if pcp ~= nil and #opc.comps > 0 then
        local a = ffi.new("int32_t[?]", 4 * #opc.comps)
        for i, c in ipairs(opc.comps) do for k = 1, 4 do a[4 * (i - 1) + k - 1] = c[k] end end
        nc = tonumber(ffi.cast("fl26_economia_comp_t", pcp)(a, #opc.comps))
      end
      local ni = 0
      local pin = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_inicial")
      local v = opc.dinamica == 1 and read_inicial(dir .. "fl26economia_inicial.tsv") or nil
      if pin ~= nil and v and #v > 0 then
        local a = ffi.new("int32_t[?]", #v)
        for i = 1, #v do a[i - 1] = v[i] end
        ni = tonumber(ffi.cast("fl26_economia_inicial_t", pin)(a, #v / 5))
      end
      log(string.format("fl26economia: dinamica %d (inercia %d/%d, titulo_liga %d, porte_passo %d, k %d; troca %d, porte_simetrico %d, reinveste %d %d %d; credito %d, folga_orc %d, piso_inicial %d, rep_pronto %d); %d competicoes; estado inicial de %d clubes",
                        opc.dinamica, opc.isobe, opc.idesce, opc.titulo_liga, opc.porte_passo, opc.k_dinamico, opc.troca, opc.porte_simetrico,
                        opc.ralvo, opc.rphi, opc.rcol, opc.credito, opc.folga_orc, opc.piso_inicial, opc.rep_pronto, nc, ni))
    elseif opc.dinamica == 1 then log("fl26economia: dinamica pedida, DLL sem fl26_economia_dinamica ou fin 0: ignorado") end
    if opc.diario == 1 then
      local pdi = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_diario")
      if pdi == nil then log("fl26economia: diario 1 pedido, DLL sem fl26_economia_diario: ignorado")
      else ffi.cast("fl26_economia_diario_t", pdi)(1, opc.diario_cobra, root .. "fl26mercado_transferencias.tsv") end
    end
    if migra == 1 and fin == 2 then
      local pv = ffi.C.fl26economia_GetProcAddress(h, "fl26_economia_verbas")
      local v = read_verbas(dir .. "fl26economia_verbas.tsv")
      if pv == nil or not v or #v == 0 then
        log("fl26economia: migra 1 sem " .. (pv == nil and "fl26_economia_verbas no DLL" or "modules/fl26economia_verbas.tsv") .. ": saves antigos seguem sem a migracao")
      else
        local arr = ffi.new("uint32_t[?]", #v)
        for i = 1, #v do arr[i - 1] = v[i] end
        ffi.cast("fl26_economia_verbas_t", pv)(arr, #v / 3)
      end
    end
  end
  drain(nil)
  if st == 0 then
    log(string.format("fl26economia: v%s -- %d divisoes, migrar %d, p8 %d, livro %d, fin %d, migra %d, diario %d (F10 = relatorio)", m.version, #divs, migrar, p8, livro, fin, migra, opc.diario))
    ctx.register("livecpk_make_key", m.make_key)
    ctx.register("key_down", m.key_down)
  else
    local msg = ({ [1] = "o fechamento/dia do mes nao e o esperado (exe diferente ou outro patch)",
                   [2] = "sem memoria executavel / VirtualProtect", [3] = "tabela de divisoes vazia" })[st] or "?"
    log("fl26economia: instalacao FALHOU (" .. st .. ") -- " .. msg .. ". Jogo intocado.")
  end
end

return m
