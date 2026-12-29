-- hf_filter.lua : pandoc Lua filter (md -> LaTeX with semantic macros) for general_looplist_manual.md
--   (copy of hadron_force_manual_tex/hf_filter.lua; changed: provenance path resolution, appendix-B rules removed,
--    language-dependent forms switched to English: headings, references, marks, contents heading;
--    equation numbers and references to equations added)
--   inline code            -> \code{...}
--   `path:line` (provenance) -> \src[link]{...};  parentheses of the form "(`a`, `:12`)" -> \srcgroup{...}
--   "Section 7.3" / "Chapter 11" / "Appendix A" -> \secref{7.3}{Section~7.3}{}
--   "Equation (3.3.2)"     -> \hfeqref{3.3.2}{Equation~(3.3.2)}
--   "(guess)" and the other entries of TAGS -> \hftag{guess}
--   $$... \tag{3.3.2}$$    -> \hfdisplay[3.3.2]{...};  $$...$$ without \tag{digits and periods} at its end -> \hfdisplay{...}
--   table / code block / header -> raw LaTeX (longtable, hfcode, \chapter ... with fixed numbers)
-- Lua's %a %d %s %w follow the C ctype and depend on the locale (in the macOS UTF-8 locale
--   %s matches 0xA0 and breaks the last byte of Japanese characters). This filter does not use them.
--   Letters, digits and spaces are written explicitly as ASCII ranges [A-Za-z] [0-9] [ \t\n\v\f\r].
-- layout parameters come from the environment:
--   HF_LINEWIDTH_PT : text width in pt,  HF_EXT_PT : extra width to the right (margin area) usable by wide objects
--   HF_LANDWIDTH_PT : text width in pt on landscape pages
--   HF_LANDEXT_PT   : extra width to the right on landscape pages, usable by tables and code blocks

local stringify = pandoc.utils.stringify
local LW  = tonumber(os.getenv('HF_LINEWIDTH_PT') or '440')
local EXT = tonumber(os.getenv('HF_EXT_PT') or '0')
local LANDW = tonumber(os.getenv('HF_LANDWIDTH_PT') or '622')   -- text width on landscape pages (= \textheight of portrait pages)
local LANDEXT = tonumber(os.getenv('HF_LANDEXT_PT') or '0')      -- on landscape pages, extra width to the right usable by tables and code blocks
local CFS_LAND = 6.0  -- code block: set it on a landscape page if its portrait R10 font size is below this
local TFS = 9.0       -- table font size (pt)
local CFS_MAX = 8.5   -- code block: largest font size (pt)
local CFS_GROW = 7.5  -- code block: below this size, try to use the margin area

-- ---------- helpers ----------
local function cp_first(s) if s == '' then return nil end return utf8.codepoint(s, 1) end
local function cp_last(s) if s == '' then return nil end return utf8.codepoint(s, utf8.offset(s, -1)) end
local function wide(cp) return cp ~= nil and cp >= 0x2E80 end
local function dispwidth(s)            -- half-width units; CJK = 2, others (incl. box drawing) = 1
  local w = 0
  for _, cp in utf8.codes(s) do w = w + (cp >= 0x2E80 and 2 or 1) end
  return w
end

local ESC = { ['\\']='\\textbackslash{}', ['{']='\\{', ['}']='\\}', ['$']='\\$', ['&']='\\&', ['#']='\\#',
              ['%']='\\%', ['_']='\\_', ['^']='\\textasciicircum{}', ['~']='\\textasciitilde{}', ['`']='\\textasciigrave{}' }

local function esc_code(s, allow_break)
  -- break points: after "/" (\\cb, penalty 0), after "_" "." "," "::" "(" "][" (\\cbb), before the ":" of a line number (\\cbc).
  -- No break inside a run of "_" (only after its last "_"): a break there hides how many "_" a name has.
  -- Keep the break points identical to code_tokens (width estimation).
  local chars = {}
  for _, cp in utf8.codes(s) do chars[#chars + 1] = utf8.char(cp) end
  local out, n = {}, #chars
  for i, ch in ipairs(chars) do
    local nxt, prv = chars[i + 1], chars[i - 1]
    if allow_break and ch == ':' and nxt and nxt:match('[0-9]') and prv and prv ~= ':' and prv ~= ' ' then out[#out + 1] = '\\cbc{}' end
    out[#out + 1] = ESC[ch] or ch
    if allow_break and i < n then
      if ch == '/' then out[#out + 1] = '\\cb{}'
      elseif (ch == '_' and nxt ~= '_') or ch == ',' then out[#out + 1] = '\\cbb{}'
      elseif ch == '.' and nxt:match('[A-Za-z]') then out[#out + 1] = '\\cbb{}'
      elseif ch == ':' and prv == ':' then out[#out + 1] = '\\cbb{}'
      elseif ch == '(' and nxt ~= ')' then out[#out + 1] = '\\cbb{}'
      elseif ch == ']' and nxt == '[' then out[#out + 1] = '\\cbb{}'
      end
    end
  end
  return table.concat(out)
end

-- is it a provenance reference: [path]:N[-M][, [:]N[-M]]...
--   path consists of ASCII letters/digits and . _ / + - * and contains at least one letter (README, INSTALL.2016-07-06, NBS_*.h, ...).
--   an empty path means "the previous file". Only the second and later line numbers may carry a leading ":".
--   Keep this condition identical to PROV in check_fidelity.py.
local function is_prov(s)
  local path, rest = s:match('^([A-Za-z0-9%._/%+%-%*]*)(:.*)$')
  if not rest then return false end
  if path ~= '' and not path:match('[A-Za-z]') then return false end
  local k = 0
  for tok0 in (rest:sub(2) .. ','):gmatch(' *([^,]*),') do
    k = k + 1
    local tok = tok0            -- Lua 5.5 does not allow assigning to the for variable
    if k > 1 then tok = tok:gsub('^:', '') end
    if not (tok:match('^[0-9]+$') or tok:match('^[0-9]+%-[0-9]+$')) then return false end
  end
  return true
end

-- ---------- resolution of provenance paths (env HF_REPO_ROOT = absolute path of this repo's root; build.sh derives it from its own location) ----------
-- If set, paths are resolved by these rules:
--   1. paths containing "*" or "<" are not resolved
--   2. if ROOT/path is a file, that file
--   3. among files with the same file name (under ROOT, outside .git/ and refs/), those ending with path.
--      exactly one: that file; several: not resolved (ambiguous); none: not resolved (nofile)
-- The result is a path relative to ROOT.
-- "previous file" (lastpath): updated by resolved provenance references and by resolved inline code that is a bare file name
-- (the whole string matches the regex [\w./+\-]+\.[\w.]+); reset to empty at every heading.
-- If not set, rule R3 applies (only paths containing "/" and no "*" get a link).
local REPO = os.getenv('HF_REPO_ROOT')
if REPO == '' then REPO = nil end
if REPO then REPO = REPO:gsub('/+$', '') end
local function shq(s) return "'" .. s:gsub("'", "'\\''") .. "'" end
local isfile_cache = {}
local function is_file(p)
  if isfile_cache[p] == nil then isfile_cache[p] = os.execute('test -f ' .. shq(p)) == true end
  return isfile_cache[p]
end
local allfiles = nil     -- file name -> list of paths relative to ROOT
local function add_files(dir)
  local p = assert(io.popen('find ' .. shq(dir) .. ' \\( -name .git -o -path ' .. shq(dir .. '/refs') .. ' \\) -prune -o ! -type d -print'))
  for f in p:lines() do
    local rel = f:sub(#dir + 2)
    local base = rel:match('([^/]*)$')
    allfiles[base] = allfiles[base] or {}
    table.insert(allfiles[base], rel)
  end
  p:close()
end
local resolve_cache = {}
local function resolve(path)       -- returns: path relative to ROOT or nil, 'ok'|'pattern'|'nofile'|'ambiguous'
  if resolve_cache[path] then return table.unpack(resolve_cache[path]) end
  local r
  if path:find('*', 1, true) or path:find('<', 1, true) then r = { nil, 'pattern' }
  elseif is_file(REPO .. '/' .. path) then r = { path, 'ok' }
  else
    if not allfiles then
      allfiles = {}
      add_files(REPO)
    end
    local hits = {}
    for _, f in ipairs(allfiles[path:match('([^/]*)$')] or {}) do
      if f:sub(-#path) == path then hits[#hits + 1] = f end
    end
    if #hits == 1 then r = { hits[1], 'ok' }
    elseif #hits > 0 then r = { nil, 'ambiguous' }
    else r = { nil, 'nofile' } end
  end
  resolve_cache[path] = r
  return r[1], r[2]
end
-- [\w./+\-]+\.[\w.]+ (whole-string match), written with ASCII ranges
-- (names containing non-ASCII characters matched by \w do not occur in the code tree, so they are not resolved)
local function is_fname(s)
  if not s:match('^[A-Za-z0-9_./+%-]+$') then return false end
  for i = 2, #s - 1 do
    if s:sub(i, i) == '.' and s:sub(i + 1):match('^[A-Za-z0-9_.]+$') then return true end
  end
  return false
end

local lastpath = nil     -- rule of MD_CONVENTIONS.md: `:123` refers to the file written last in the same section
local in_table = false
local in_header = false  -- inside headings, "Appendix X" is not linked
local in_codesrc = false -- provenance parentheses right after a code block (\hfcodesrc)
local nprov, nlinked, ngroup, nbare, ncodesrc = 0, 0, 0, 0, 0
local nunres = {}        -- number of unresolved references (per reason)
local noutside = 0       -- number of links outside ROOT

local function make_src(s, bare)
  nprov = nprov + 1
  local path, line = s:match('^([^:]*):([0-9]+)')
  local link = nil
  if REPO then
    local target = lastpath
    if path ~= '' then
      local r, st = resolve(path)
      if r then lastpath = r end
      target = r
      if not r then nunres[st] = (nunres[st] or 0) + 1 end
    elseif not lastpath then nunres['no previous file'] = (nunres['no previous file'] or 0) + 1 end
    -- targets outside ROOT (starting with "../") are also linked, as paths relative to ROOT
    if target and target:sub(1, 3) == '../' then noutside = noutside + 1 end
    if target then link = target .. ':' .. line end
  elseif path ~= '' then
    if path:find('/', 1, true) and not path:find('*', 1, true) then lastpath = path; link = path .. ':' .. line else lastpath = nil end
  elseif lastpath then
    link = lastpath .. ':' .. line
  end
  -- no line break at "-" inside a provenance reference (line ranges, file names)
  local body = esc_code(s, true):gsub('%-', '\\hfhyph{}')
  local mac = '\\src'
  if bare then mac = '\\srcnb'; nbare = nbare + 1 end   -- provenance without backquotes (A-1)
  if link then nlinked = nlinked + 1; return mac .. '[' .. link .. ']{' .. body .. '}' end
  return mac .. '{' .. body .. '}'
end

local function raw(s) return pandoc.RawInline('latex', s) end

local TAGS = { '(guess)', '(code comment)', '(general knowledge)' }
local function split_tags(str, out)
  local s = str
  while true do
    local bi, bj, bt = nil, nil, nil
    for _, t in ipairs(TAGS) do
      local i, j = s:find(t, 1, true)
      if i and (not bi or i < bi) then bi, bj, bt = i, j, t end
    end
    if not bi then break end
    if bi > 1 then out:insert(pandoc.Str(s:sub(1, bi - 1))) end
    out:insert(raw('\\hftag{' .. bt:sub(2, -2) .. '}'))
    s = s:sub(bj + 1)
  end
  if s ~= '' then out:insert(pandoc.Str(s)) end
end

-- provenance without backquotes, with no ":" on the second and later items (K): when the text from just after "(" up to ")"
-- consists only of ":N[-M]" and "N[-M]" (no ":") separated by "," and zero or more spaces, the whole content of the parentheses
-- becomes one RawInline('hfbare'). The parentheses may span Str and Space elements only.
-- Forms that mix items with and without ":" (second and later) are not converted; they are counted and reported on stderr.
local nbare_mixed = 0
local function bare_multi_kind(buf)      -- 'K' | 'mixed' | nil
  local first = buf:match('^:[0-9]+%-[0-9]+') or buf:match('^:[0-9]+')
  if not first then return nil end
  local rest, n, ncolon = buf:sub(#first + 1), 0, 0
  while rest ~= '' do
    local sep = rest:match('^, *')
    if not sep then return nil end
    rest = rest:sub(#sep + 1)
    local it = rest:match('^:?[0-9]+%-[0-9]+') or rest:match('^:?[0-9]+')
    if not it then return nil end
    n = n + 1
    if it:sub(1, 1) == ':' then ncolon = ncolon + 1 end
    rest = rest:sub(#it + 1)
  end
  if n == 0 or ncolon == n then return nil end
  if ncolon == 0 then return 'K' end
  return 'mixed'
end
local function join_bare_multi(inls)
  local out = pandoc.List()
  local i, pending = 1, nil
  while pending or i <= #inls do
    local el
    if pending then el = pending; pending = nil else el = inls[i]; i = i + 1 end
    local converted = false
    if el.t == 'Str' then
      local from = 1
      while true do
        local p = el.text:find('%(:[0-9]', from)
        if not p then break end
        -- the string from after "(" to before ")". ce = 0: ")" is inside el; ce = m: inside inls[m]
        local buf, ce, cpos = el.text:sub(p + 1), nil, nil
        local r = buf:find(')', 1, true)
        if r then buf = buf:sub(1, r - 1); ce = 0; cpos = p + r
        else
          local m = i
          while m <= #inls and (inls[m].t == 'Str' or inls[m].t == 'Space') do
            local t = inls[m].t == 'Space' and ' ' or inls[m].text
            local r2 = t:find(')', 1, true)
            if r2 then buf = buf .. t:sub(1, r2 - 1); ce = m; cpos = r2; break end
            buf = buf .. t; m = m + 1
          end
        end
        local kind = ce and bare_multi_kind(buf)
        if kind == 'K' then
          out:insert(pandoc.Str(el.text:sub(1, p)))
          out:insert(pandoc.RawInline('hfbare', buf))
          if ce == 0 then pending = pandoc.Str(el.text:sub(cpos))
          else pending = pandoc.Str(inls[ce].text:sub(cpos)); i = ce + 1 end
          converted = true
          break
        elseif kind == 'mixed' then
          nbare_mixed = nbare_mixed + 1
          io.stderr:write('[hf_filter] mixed provenance without backquotes (not converted): (' .. buf .. ')\n')
        end
        from = p + 1
      end
    end
    if not converted then out:insert(el) end
  end
  return out
end

-- provenance without backquotes (A-1): ":N" ":N-M" inside a Str, preceded by "(" "," U+3001 or the start of the Str,
-- followed by ")" "," U+3001 or the end of the Str, is cut out into a temporary element RawInline('hfbare').
-- Those that do not end up in provenance parentheses are turned back into Str inside inl_fn.
local function split_bare(inls)
  local out = pandoc.List()
  for _, el in ipairs(inls) do
    if el.t == 'Str' and el.text:find(':[0-9]') then
      local s, pos, i = el.text, 1, 1
      while true do
        local a, b = s:find(':[0-9]+', i)
        if not a then break end
        local c, d = s:find('^%-[0-9]+', b + 1)
        if c then b = d end
        local p1, n1 = s:sub(a - 1, a - 1), s:sub(b + 1, b + 1)
        local okprev = a == 1 or p1 == '(' or p1 == ',' or (a > 3 and s:sub(a - 3, a - 1) == '、')
        local oknext = b == #s or n1 == ')' or n1 == ',' or s:sub(b + 1, b + 3) == '、'
        if okprev and oknext then
          if a > pos then out:insert(pandoc.Str(s:sub(pos, a - 1))) end
          out:insert(pandoc.RawInline('hfbare', s:sub(a, b)))
          pos = b + 1
        end
        i = b + 1
      end
      if pos <= #s then out:insert(pandoc.Str(s:sub(pos))) end
    else
      out:insert(el)
    end
  end
  return out
end
local function is_bare(e) return e and e.t == 'RawInline' and e.format == 'hfbare' end
local function is_item(e) return e and ((e.t == 'Code' and is_prov(e.text)) or is_bare(e)) end

-- kind-of-statement marks whose parentheses continue with a sentence (C): the whole parenthesized text is set in the \hftag colour
local TAGOPEN = { '(guess:', '(code comment:' }
local ntagspan, ntagopen_fail = 0, 0
local function tag_spans(lst)
  local out = pandoc.List()
  local k = 1
  local pending = nil       -- Str being processed (rest after the previous mark)
  while k <= #lst or pending do
    local el = pending or lst[k]
    if not pending then k = k + 1 end
    pending = nil
    local bi = nil
    if el.t == 'Str' then
      for _, t in ipairs(TAGOPEN) do
        local i = el.text:find(t, 1, true)
        if i and (not bi or i < bi) then bi = i end
      end
    end
    if not bi then out:insert(el)
    else
      -- search the matching ")" in the Str elements of the same inline list (only half-width parentheses are counted)
      local depth, ek, ep = 0, nil, nil
      local function scan(s, from)
        for p = from, #s do
          local ch = s:sub(p, p)
          if ch == '(' then depth = depth + 1
          elseif ch == ')' then depth = depth - 1; if depth == 0 then return p end end
        end
      end
      ep = scan(el.text, bi)
      if ep then ek = 0 else
        for m = k, #lst do
          if lst[m].t == 'Str' then ep = scan(lst[m].text, 1); if ep then ek = m; break end end
        end
      end
      if not ep then
        ntagopen_fail = ntagopen_fail + 1
        io.stderr:write('[hf_filter] tag without closing parenthesis: ' .. el.text .. '\n')
        out:insert(el)
      else
        ntagspan = ntagspan + 1
        if bi > 1 then out:insert(pandoc.Str(el.text:sub(1, bi - 1))) end
        out:insert(raw('{\\hftagcolor '))
        local rest
        if ek == 0 then
          out:insert(pandoc.Str(el.text:sub(bi, ep))); rest = el.text:sub(ep + 1)
        else
          out:insert(pandoc.Str(el.text:sub(bi)))
          for m = k, ek - 1 do
            local e = lst[m]
            -- do not carry the colour into footnotes (\srcgroup): close the colour group, place it, and reopen afterwards
            if e.t == 'RawInline' and e.text:sub(1, 10) == '\\srcgroup{' then
              out:insert(raw('}')); out:insert(e); out:insert(raw('{\\hftagcolor '))
            else out:insert(e) end
          end
          out:insert(pandoc.Str(lst[ek].text:sub(1, ep))); rest = lst[ek].text:sub(ep + 1)
          k = ek + 1
        end
        out:insert(raw('}'))
        if rest ~= '' then pending = pandoc.Str(rest) end
      end
    end
  end
  return out
end

-- marks of more than one word: join "(code" and "comment" (and "(general" and "knowledge"), separated by a
-- Space or SoftBreak and followed by ")" or ":", into one Str with a single space, so that TAGS and TAGOPEN
-- are found inside one Str. check_fidelity.py (8) and check_latin.py see the same text.
local MULTI = { { '(code', 'comment' }, { '(general', 'knowledge' } }
local function join_marks(inls)
  local out, i = pandoc.List(), 1
  while i <= #inls do
    local a, b, c = inls[i], inls[i + 1], inls[i + 2]
    local joined = false
    if a.t == 'Str' and b and (b.t == 'Space' or b.t == 'SoftBreak') and c and c.t == 'Str' then
      for _, m in ipairs(MULTI) do
        if a.text:sub(-#m[1]) == m[1] and c.text:sub(1, #m[2]) == m[2] then
          local nx = c.text:sub(#m[2] + 1, #m[2] + 1)
          if nx == ')' or nx == ':' then
            inls[i + 2] = pandoc.Str(a.text .. ' ' .. c.text); i = i + 2; joined = true
          end
          break
        end
      end
    end
    if not joined then out:insert(a); i = i + 1 end
  end
  return out
end

-- ---------- pass 2: inlines ----------
local function inl_fn(inls)
  inls = split_bare(join_bare_multi(join_marks(inls)))
  local out = pandoc.List()
  local i, n = 1, #inls
  while i <= n do
    local el = inls[i]
    local handled = false
    if is_item(el) then
      local prev = out[#out]
      if prev and prev.t == 'Str' and prev.text:sub(-1) == '(' then
        local grp, seps, j = { el }, {}, i
        while true do
          local a, b, c = inls[j + 1], inls[j + 2], inls[j + 3]
          local sep = a and a.t == 'Str' and (a.text == ',' or a.text == '、')
          local mac = sep and (a.text == ',' and '\\srcsep ' or '\\srcsepj ')   -- keep the separators as written in the md
          if sep and b and b.t == 'Space' and is_item(c) then grp[#grp + 1] = c; seps[#seps + 1] = mac; j = j + 3
          elseif sep and is_item(b) then grp[#grp + 1] = b; seps[#seps + 1] = mac; j = j + 2
          else break end
        end
        local nx = inls[j + 1]
        if nx and nx.t == 'Str' and nx.text:sub(1, 1) == ')' then
          prev.text = prev.text:sub(1, -2)
          if prev.text == '' then out:remove() end
          local parts = {}
          for k, c in ipairs(grp) do parts[#parts + 1] = (k > 1 and seps[k - 1] or '') .. make_src(c.text, is_bare(c)) end
          ngroup = ngroup + 1
          local gmac = in_table and '\\srcgroupinline{' or '\\srcgroup{'
          if in_codesrc then gmac = '\\hfcodesrc{'; ncodesrc = ncodesrc + 1 end
          -- a footnote mark follows the preceding word directly: drop the space before the parentheses
          -- (English text writes "word (`path:1`)"; only when "(" was a Str of its own)
          if gmac == '\\srcgroup{' and prev.text == '' and out[#out] and (out[#out].t == 'Space' or out[#out].t == 'SoftBreak') then
            out:remove()
          end
          out:insert(raw(gmac .. table.concat(parts) .. '}'))
          nx.text = nx.text:sub(2)
          i = j + 1
          handled = true
        end
      end
      if not handled then
        if is_bare(el) then out:insert(pandoc.Str(el.text)) else out:insert(raw(make_src(el.text))) end
        i = i + 1
      end
    elseif el.t == 'Code' then
      if REPO and is_fname(el.text) then
        local r = resolve(el.text)
        if r then lastpath = r end
      end
      -- inside tables, insert break points regardless of length (model spec 4.8)
      out:insert(raw('\\code{' .. esc_code(el.text, in_table or dispwidth(el.text) >= 20) .. '}')); i = i + 1
    elseif el.t == 'Math' and el.mathtype == 'DisplayMath' then
      -- a \tag of any other form stays in the formula; check_fidelity.py (9) stops the build for it.
      -- The text before \tag is kept as it is: removing a space after "\" or a newline after a % comment changes the formula
      local body, num = el.text:match('^(.-)\\tag{([0-9][0-9%.]*)}[ \t\n\v\f\r]*$')
      if num then out:insert(raw('\\hfdisplay[' .. num .. ']{' .. body .. '}'))
      else out:insert(raw('\\hfdisplay{' .. el.text .. '}')) end
      i = i + 1
    elseif el.t == 'Str' then
      if el.text ~= '' then split_tags(el.text, out) end
      i = i + 1
    else
      out:insert(el); i = i + 1
    end
  end
  -- after turning unused ":N" back into Str, join adjacent Str elements
  local merged = pandoc.List()
  for _, e in ipairs(out) do
    local p = merged[#merged]
    if e.t == 'Str' and p and p.t == 'Str' then merged[#merged] = pandoc.Str(p.text .. e.text) else merged:insert(e) end
  end
  out = merged

  -- references "Section N.M", "Chapter N", "Appendix X", "Equation (S.k)" (MD_CONVENTIONS.md): a Str ending in the word (the
  -- character before the word, if any, is not a letter), a Space, and a Str starting with the number. Section and
  -- Chapter take digits and dots (trailing dots go back to the text); Appendix takes one capital letter. The
  -- character after the number must not be a letter or digit, and after an appendix letter not "." plus a digit.
  -- Equation takes digits and dots in ASCII parentheses; anything may follow the closing parenthesis.
  -- Appendix references are not linked inside headings. check_fidelity.py (7) and (10) count the same forms in the md.
  local REFWORDS = { 'Section', 'Chapter', 'Appendix', 'Equation' }
  local o2, k = pandoc.List(), 1
  while k <= #out do
    local a, b, c = out[k], out[k + 1], out[k + 2]
    local done = false
    if a.t == 'Str' and b and b.t == 'Space' and c and c.t == 'Str' then
      for _, w in ipairs(REFWORDS) do
        local pre = (a.text:sub(-#w) == w) and a.text:sub(1, -#w - 1) or nil
        if pre and not pre:match('[A-Za-z]$') then
          local num, rest = nil, nil
          if w == 'Appendix' then
            if not in_header then
              num, rest = c.text:match('^([A-Z])(.*)$')
              if num and (rest:match('^[A-Za-z0-9]') or rest:match('^%.[0-9]')) then num = nil end
            end
          elseif w == 'Equation' then
            num, rest = c.text:match('^%(([0-9][0-9%.]*)%)(.*)$')
          else
            num, rest = c.text:match('^([0-9][0-9%.]*)(.*)$')
            if num then
              local t = num:match('%.+$')
              if t then num = num:sub(1, -#t - 1); rest = t .. rest end
              if rest:match('^[A-Za-z0-9]') then num = nil end
            end
          end
          if num then
            if pre ~= '' then o2:insert(pandoc.Str(pre)) end
            if w == 'Equation' then o2:insert(raw('\\hfeqref{' .. num .. '}{' .. w .. '~(' .. num .. ')}'))
            else o2:insert(raw('\\secref{' .. num .. '}{' .. w .. '~' .. num .. '}{}')) end
            if rest ~= '' then out[k + 2] = pandoc.Str(rest); k = k + 2 else k = k + 3 end
            done = true
          end
          break
        end
      end
    end
    if not done then o2:insert(a); k = k + 1 end
  end
  -- drop spaces between Japanese and Latin text (left to LuaTeX-ja's xkanjiskip)
  local o3 = pandoc.List()
  for m, e in ipairs(o2) do
    local drop = false
    if e.t == 'Space' or e.t == 'SoftBreak' then
      local p, q = o2[m - 1], o2[m + 1]
      local pw = p and p.t == 'Str' and wide(cp_last(p.text))
      local qw = q and q.t == 'Str' and wide(cp_first(q.text))
      local pd = p and p.t == 'RawInline' and p.text:match('^\\hfdisplay')
      if pw or qw or pd then drop = true end
      -- references to other documents, "Sec. 7.2" and "App. A", stay plain text; the space after the
      -- abbreviation becomes "~" (inter-word space, not a sentence space, and no line break)
      local pt = p and p.t == 'Str' and p.text
      local qt = q and q.t == 'Str' and q.text
      if pt and qt and ((pt:match('^Sec%.$') or pt:match('[^A-Za-z]Sec%.$')) and qt:match('^[0-9]')
          or (pt:match('^App%.$') or pt:match('[^A-Za-z]App%.$')) and qt:match('^[A-Z]')) then
        o3:insert(raw('~')); drop = true
      end
    end
    if not drop then o3:insert(e) end
  end
  return tag_spans(o3)
end

-- when the paragraph right after a code block starts with a line of provenance parentheses (backquoted provenance only) (A-3),
-- take the parentheses out of the paragraph, put them in a Div of class "hfcodesrc", and place it after the code block.
-- The parentheses must be followed by a SoftBreak or the end of the paragraph. Pass 2 turns them into \hfcodesrc{...}.
local function attach_code_src(blocks)
  local out = pandoc.List()
  local i = 1
  while i <= #blocks do
    local b, nb = blocks[i], blocks[i + 1]
    out:insert(b)
    i = i + 1
    if b.t == 'CodeBlock' and nb and nb.t == 'Para' then
      local c = nb.content
      local isp = function(e) return e and e.t == 'Code' and is_prov(e.text) end
      if c[1] and c[1].t == 'Str' and c[1].text == '(' and isp(c[2]) then
        local j = 2
        while true do
          local a, x, y = c[j + 1], c[j + 2], c[j + 3]
          local sep = a and a.t == 'Str' and (a.text == ',' or a.text == '、')
          if sep and x and x.t == 'Space' and isp(y) then j = j + 3
          elseif sep and isp(x) then j = j + 2
          else break end
        end
        local cl, nx = c[j + 1], c[j + 2]
        if cl and cl.t == 'Str' and cl.text == ')' and (not nx or nx.t == 'SoftBreak') then
          local grp, rest = pandoc.List(), pandoc.List()
          for m = 1, j + 1 do grp:insert(c[m]) end
          for m = j + 3, #c do rest:insert(c[m]) end
          out:insert(pandoc.Div({ pandoc.Plain(grp) }, pandoc.Attr('', { 'hfcodesrc' })))
          if #rest > 0 then out:insert(pandoc.Para(rest)) end
          i = i + 1
        end
      end
    end
  end
  return out
end

-- ---------- pass 1: headers (strip the numbers written in md) and table measuring ----------
local GREEK = { alpha='α', beta='β', gamma='γ', delta='δ', epsilon='ε', zeta='ζ', eta='η', theta='θ', iota='ι',
  kappa='κ', lambda='λ', mu='μ', nu='ν', xi='ξ', pi='π', rho='ρ', sigma='σ', tau='τ', upsilon='υ', phi='φ', chi='χ',
  psi='ψ', omega='ω', Gamma='Γ', Delta='Δ', Theta='Θ', Lambda='Λ', Xi='Ξ', Pi='Π', Sigma='Σ', Upsilon='Υ', Phi='Φ',
  Psi='Ψ', Omega='Ω' }
-- bookmark string: the md heading text (without the number). In math, Greek letter commands are replaced by Unicode characters
-- and braces are removed. TeX special characters are escaped (a form \pdfstringdef can read).
local function bookmark_of(inls)
  local d = pandoc.Plain(inls):walk { Math = function(m)
    local t = m.text:gsub('\\([A-Za-z]+)', function(w) return GREEK[w] end):gsub('[{}]', '')
    return pandoc.Str(t)
  end }
  local s = stringify(d)
  local out = {}
  for _, cp in utf8.codes(s) do local ch = utf8.char(cp); out[#out + 1] = ESC[ch] or ch end
  return table.concat(out)
end

local function strip_number(h)
  local c = h.content
  if h.level == 2 and #c >= 4 and c[1].t == 'Str' and c[1].text == 'Chapter' and c[2].t == 'Space'
      and c[3].t == 'Str' and c[3].text:match('^[0-9]+:$') and c[4].t == 'Space' then
    h.attributes['hfnum'] = c[3].text:sub(1, -2)    -- "## Chapter 3: Title"
    for _ = 1, 4 do c:remove(1) end
  elseif h.level == 2 and #c >= 4 and c[1].t == 'Str' and c[1].text == 'Appendix' and c[2].t == 'Space'
      and c[3].t == 'Str' and c[3].text:match('^[A-Z]:$') and c[4].t == 'Space' then
    h.attributes['hfnum'] = c[3].text:sub(1, 1)     -- "## Appendix A: Title": an appendix chapter
    h.attributes['hfapp'] = '1'
    for _ = 1, 4 do c:remove(1) end
  elseif h.level >= 3 and #c >= 2 and c[1].t == 'Str' and c[2].t == 'Space'
      and (c[1].text:match('^[0-9]+%.[0-9%.]*[0-9]$') or c[1].text:match('^[A-Z]%.[0-9%.]*[0-9]$')) then
    h.attributes['hfnum'] = c[1].text
    c:remove(1); c:remove(1)
  end
  h.content = c
  h.attributes['hfbm'] = bookmark_of(c)
  return h
end

-- ---------- unbreakable words (model spec 4.8) ----------
-- Turn a cell's content into a sequence of break opportunities (BR) and characters, and return the largest display width between break opportunities.
--   inline code and provenance: breaks at the R1 positions, spaces, and around Japanese characters. Provenance counts 0.82 times.
--   plain text: breaks at spaces and around Japanese characters. No break inside Latin words (hyphenation is ignored).
--   math: one word as a whole. Width estimated as the number of characters, counting a command as 1 and dropping braces, ^, _ and spaces.
-- Japanese line-start / line-end prohibition (characters whose luatexja prebreakpenalty / postbreakpenalty is 10000).
-- A break opportunity around a Japanese character disappears if the next character is in KIN_PRE or the previous one is in KIN_POST.
local KIN_PRE, KIN_POST = {}, {}
for _, cp in utf8.codes(':),.;!?]-、。，．・：；？！ー〜）」』】〕〉》］｝ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮヵヶ々') do KIN_PRE[utf8.char(cp)] = true end
for _, cp in utf8.codes('([（「『【〔〈《［｛') do KIN_POST[utf8.char(cp)] = true end
local SOFT = {}
-- header-row cells are set in bold gothic, so non-Japanese characters count HDR_SCALE times
local HDR_SCALE = 1.25
-- characters counted as full width when estimating table widths. LuaTeX-ja sets some characters with cp < 0x2E80 as full-width Japanese.
-- The ranges were fixed by measuring the widths of characters in the tables of the two md files of the model: Greek, U+2014, U+2015, U+2026, U+2192,
-- U+2212, U+221A are full width, U+2013 half width, U+00B1 and U+00D7 Latin. Box drawing (from U+2500) is made Latin by the sty.
-- Column counting for code blocks (dispwidth) does not use this function.
local function wide_tex(cp)
  if cp == nil then return false end
  if cp >= 0x2E80 then return true end
  if cp >= 0x0370 and cp <= 0x03FF then return true end
  if cp >= 0x2010 and cp <= 0x24FF then return cp ~= 0x2013 end
  return false
end
local function hdr_width(s, hs)
  local w = 0
  for _, cp in utf8.codes(s) do w = w + (wide_tex(cp) and 2 or hs) end
  return w
end

local function code_tokens(s, scale, put)
  local chars = {}
  for _, cp in utf8.codes(s) do chars[#chars + 1] = utf8.char(cp) end
  local n = #chars
  for i, ch in ipairs(chars) do
    local nxt, prv = chars[i + 1], chars[i - 1]
    if ch == ' ' then put(nil)
    elseif wide_tex(utf8.codepoint(ch)) then put(SOFT); put(ch, scale); put(SOFT)
    else
      if ch == ':' and nxt and nxt:match('[0-9]') and prv and prv ~= ':' and prv ~= ' ' then put(nil) end
      put(ch, scale)
      if i < n and (ch == '/' or (ch == '_' and nxt ~= '_') or ch == ',' or (ch == '.' and nxt:match('[A-Za-z]'))
          or (ch == ':' and prv == ':') or (ch == '(' and nxt ~= ')') or (ch == ']' and nxt == '[')) then put(nil) end
    end
  end
end

local function longest_unbreakable(blocks, hs)
  hs = hs or 1
  local best, cur, soft, last = 0, 0, false, nil
  local function brk() best = math.max(best, cur); cur = 0 end
  local function put(t, scale)
    if t == nil then brk(); soft = false; last = nil
    elseif t == SOFT then soft = true
    else
      if soft and not (KIN_PRE[t] or (last and KIN_POST[last])) then brk() end
      soft = false
      cur = cur + hdr_width(t, (scale or 1) * hs); last = t
    end
  end
  local function inl(xs)
    for _, x in ipairs(xs) do
      if x.t == 'Space' or x.t == 'SoftBreak' or x.t == 'LineBreak' then put(nil)
      elseif x.t == 'Str' then
        for _, cp in utf8.codes(x.text) do
          if wide_tex(cp) then put(SOFT); put(utf8.char(cp)); put(SOFT) else put(utf8.char(cp)) end
        end
      elseif x.t == 'Code' then code_tokens(x.text, is_prov(x.text) and 0.82 or 1, put)
      elseif x.t == 'Math' then
        put((x.text:gsub('\\[A-Za-z]+', 'x'):gsub('[{}%^_ ]', '')))
      elseif x.content then inl(x.content)
      else put(stringify(x)) end
    end
  end
  pandoc.Div(blocks):walk { Plain = function(p) put(nil); inl(p.content); put(nil) end,
                            Para = function(p) put(nil); inl(p.content); put(nil) end }
  put(nil)
  return best
end

local function measure(tbl)
  -- natural width per column (in half-width characters). Provenance is set small, so it counts 0.82 times
  local st = pandoc.utils.to_simple_table(tbl)
  local nat = {}
  local function cellwidth(cell, hs)
    local d = pandoc.Div(cell):walk { Code = function(c)
      if is_prov(c.text) then return pandoc.Str(string.rep('x', math.ceil(hdr_width(c.text, 1) * 0.82))) end
    end }
    return hdr_width(stringify(d), hs)
  end
  local function upd(cells, hs)
    for j, cell in ipairs(cells) do nat[j] = math.max(nat[j] or 0, cellwidth(cell, hs)) end
  end
  upd(st.headers, HDR_SCALE)
  for _, r in ipairs(st.rows) do upd(r, 1) end
  tbl.attributes['hfnat'] = table.concat(nat, ',')
  -- minimum width per column (in half-width characters): the longest display width of an unbreakable word. Header rows count too
  local minu = {}
  for j, cell in ipairs(st.headers) do minu[j] = math.max(minu[j] or 0, longest_unbreakable(cell, HDR_SCALE)) end
  for _, r in ipairs(st.rows) do
    for j, cell in ipairs(r) do minu[j] = math.max(minu[j] or 0, longest_unbreakable(cell)) end
  end
  local mm = {}
  for j = 1, #minu do mm[j] = string.format('%.2f', minu[j]) end
  tbl.attributes['hfmin'] = table.concat(mm, ',')
  return tbl
end

-- ---------- pass 3: blocks ----------
local function tex_of(blocks)
  local s = pandoc.write(pandoc.Pandoc(blocks), 'latex')
  return (s:gsub('[ \t\n\v\f\r]+$', ''))
end

local function list_of(attr)
  local t = {}
  for v in attr:gmatch('[^,]+') do t[#t + 1] = tonumber(v) end
  return t
end

-- sum of the minimum column widths (pt) plus the inter-column spaces. minu: per-column display width of unbreakable words (attribute hfmin)
local function min_total(minu, fs)
  local t = (#minu - 1) * 10
  for j = 1, #minu do t = t + minu[j] * 0.5 * fs * 1.04 + 3 end
  return t
end

-- column widths. If minu is given, every column is at least its minimum width (longest unbreakable word). fs: font size (default TFS)
local function col_widths(nat, W, minu, fs)
  fs = fs or TFS
  local n, sep = #nat, 10          -- 2*\tabcolsep = 10pt
  local avail = W - (n - 1) * sep
  local w, total = {}, 0
  for j = 1, n do w[j] = nat[j] * 0.5 * fs * 1.04 + 3; total = total + w[j] end
  if total <= avail then return w, false end
  local natw = {}
  for j = 1, n do natw[j] = w[j] end
  local fixed = {}
  for _ = 1, n do
    local fsum, wsum, nflex = 0, 0, 0
    for j = 1, n do if fixed[j] then fsum = fsum + w[j] else nflex = nflex + 1 end end
    if nflex == 0 then break end
    local thr = (avail - fsum) / nflex * 0.75
    local changed = false
    for j = 1, n do if not fixed[j] and w[j] <= thr then fixed[j] = true; changed = true end end
    if not changed then
      fsum, wsum = 0, 0
      for j = 1, n do if fixed[j] then fsum = fsum + w[j] else wsum = wsum + math.sqrt(w[j]) end end
      for j = 1, n do if not fixed[j] then w[j] = (avail - fsum) * math.sqrt(w[j]) / wsum end end
      break
    end
  end
  -- columns below their minimum width are fixed at it; the remaining width is redistributed among the other columns (by the square root of natural width)
  if minu then
    for _ = 1, n do
      local changed = false
      for j = 1, n do
        local m = minu[j] * 0.5 * fs * 1.04 + 3
        if not fixed[j] and w[j] < m then fixed[j] = true; w[j] = m; changed = true end
      end
      if not changed then break end
      local fsum, wsum = 0, 0
      for j = 1, n do if fixed[j] then fsum = fsum + w[j] else wsum = wsum + math.sqrt(natw[j]) end end
      for j = 1, n do if not fixed[j] then w[j] = (avail - fsum) * math.sqrt(natw[j]) / wsum end end
    end
  end
  return w, true
end

-- font size of a landscape table: the largest value at which all columns at natural width (same estimate as R9, chars x 0.5 x fs x 1.04 + 3pt)
-- fit in width W. Capped at the body table size TFS. Truncated to 0.1pt.
local function land_fontsize(nat, W)
  local n, s = #nat, 0
  for j = 1, n do s = s + nat[j] end
  local fs = (W - (n - 1) * 10 - 3 * n) / (0.5 * 1.04 * s)
  return math.min(TFS, math.floor(fs * 10) / 10)
end

-- font size of a wrapping table on a landscape page: TFS. Lowered to the largest fitting value only when the sum of minimum widths
-- exceeds LANDW + LANDEXT (truncated to 0.1pt).
local function land_wrap_fontsize(minu)
  local W = LANDW + LANDEXT
  if min_total(minu, TFS) <= W then return TFS end
  local n, s = #minu, 0
  for j = 1, n do s = s + minu[j] end
  return math.floor((W - (n - 1) * 10 - 3 * n) / (0.5 * 1.04 * s) * 10) / 10
end

local ntab_wide = 0
local function render_table(tbl)
  local st = pandoc.utils.to_simple_table(tbl)
  local nat = {}
  for v in tbl.attributes['hfnat']:gmatch('[^,]+') do nat[#nat + 1] = tonumber(v) end
  local land = tbl.attributes['hfland']
  local minu = list_of(tbl.attributes['hfmin'])
  local w, squeezed = col_widths(nat, LW, minu)
  local ext = 0
  if squeezed and EXT > 0 and not land then ext = EXT; w, squeezed = col_widths(nat, LW + EXT, minu) end
  if ext > 0 then ntab_wide = ntab_wide + 1 end
  local fsline = nil
  if land == 'wrap' then
    -- table on a landscape page (wrapping): column widths by R9 with width LANDW + LANDEXT. Font size from land_wrap_fontsize
    local fs = land_wrap_fontsize(minu)
    ext = LANDEXT
    w, squeezed = col_widths(nat, LANDW + LANDEXT, minu, fs)
    if fs < TFS then fsline = string.format('\\fontsize{%.1f}{%.2f}\\selectfont', fs, fs * 13.2 / TFS) end
    io.stderr:write(string.format('[hf_filter] landscape table (wrap): %d cols, %d rows, min total %.1fpt (9pt) -> %.1fpt\n',
      #nat, #st.rows, min_total(minu, TFS), fs))
  end
  local spec = {}
  -- truncate to 0.1pt (rounding can make the sum of column widths exceed the text width)
  for j = 1, #w do spec[j] = string.format('>{\\raggedright\\arraybackslash}p{%.1fpt}', math.floor(w[j] * 10) / 10) end
  if land == 'nowrap' then
    -- table on a landscape page: columns l (no wrapping). Font size from land_fontsize
    local fs = land_fontsize(nat, LANDW + LANDEXT)
    for j = 1, #nat do spec[j] = 'l' end
    fsline = string.format('\\fontsize{%.1f}{%.2f}\\selectfont\\setlength\\LTright{%.1fpt plus 1fill}', fs, fs * 13.2 / TFS, -LANDEXT)
    io.stderr:write(string.format('[hf_filter] landscape table: %d cols, %d rows, natural widths %s -> %.1fpt\n',
      #nat, #st.rows, tbl.attributes['hfnat'], fs))
  end
  local function row(cells, hdr)
    local t = {}
    for j, cell in ipairs(cells) do
      local s = tex_of(cell)
      t[j] = hdr and ('\\hfth{' .. s .. '}') or s
    end
    return table.concat(t, ' & ') .. ' \\\\'
  end
  local L = {}
  L[#L + 1] = string.format('\\begin{hftable}{%.1f}', ext)
  if fsline then L[#L + 1] = fsline end
  L[#L + 1] = '\\begin{longtable}{@{}' .. table.concat(spec) .. '@{}}'
  local head = '\\toprule\n' .. row(st.headers, true) .. '\n\\midrule'
  L[#L + 1] = head .. '\n\\endfirsthead'
  L[#L + 1] = head .. '\n\\endhead'
  L[#L + 1] = '\\hfrowrule\n\\endfoot'
  L[#L + 1] = '\\bottomrule\n\\endlastfoot'
  for r, cells in ipairs(st.rows) do
    L[#L + 1] = row(cells, false) .. (r < #st.rows and '\n\\hfrowrule' or '')
  end
  L[#L + 1] = '\\end{longtable}'
  L[#L + 1] = '\\end{hftable}'
  return pandoc.RawBlock('latex', table.concat(L, '\n'))
end

local function code_maxw(text)
  local maxw = 1
  for line in (text .. '\n'):gmatch('(.-)\n') do maxw = math.max(maxw, dispwidth(line)) end
  return maxw
end

local function render_code(cb)
  local maxw = code_maxw(cb.text)
  local pad = 13
  local fs, grow = math.min(CFS_MAX, (LW - pad) / (0.5 * maxw)), 0
  if fs < CFS_GROW and EXT > 0 then fs = math.min(CFS_MAX, (LW + EXT - pad) / (0.5 * maxw)); grow = EXT end
  if cb.attributes['hfland'] then
    -- code block on a landscape page: R10 with width LANDW + LANDEXT
    fs = math.min(CFS_MAX, (LANDW + LANDEXT - pad) / (0.5 * maxw)); grow = LANDEXT
  end
  fs = math.floor(fs * 10) / 10
  io.stderr:write(string.format('[hf_filter] code block: max width %d cols -> %.1fpt%s\n', maxw, fs, grow > 0 and ' (uses margin area)' or ''))
  return pandoc.RawBlock('latex', string.format(
    '\\begin{hfcode}{%.1f}{%.2f}{%.1f}\n\\begin{Verbatim}\n%s\n\\end{Verbatim}\n\\end{hfcode}', fs, fs * 1.34, grow, cb.text))
end

local CMD = { [2] = 'chapter', [3] = 'section', [4] = 'subsection', [5] = 'subsubsection' }
local app_started = false   -- whether \appendix has been emitted in this tex
local function render_header(h)
  local cmd = CMD[h.level]
  if not cmd then return nil end
  local title = tex_of({ pandoc.Plain(h.content) })
  local bm = h.attributes['hfbm']
  local num = h.attributes['hfnum']
  if not num then
    -- unnumbered heading: no counter step, not in the TOC, only in the bookmarks (bookmark level = number of # in md - 2)
    -- \hfbookmark goes at the start of the heading text (the anchor lands above the heading line)
    return pandoc.RawBlock('latex', '\\' .. cmd .. '*{\\hfbookmark{' .. (h.level - 2) .. '}{' .. bm .. '}' .. title .. '}')
  end
  local pre = ''
  if h.attributes['hfapp'] then
    if not app_started then pre = '\\appendix\n'; app_started = true end
    pre = pre .. string.format('\\setcounter{%s}{%d}\n', cmd, string.byte(num) - string.byte('A'))
  else
    pre = string.format('\\setcounter{%s}{%d}\n', cmd, tonumber(num:match('([0-9]+)$')) - 1)
  end
  local lab = '\\label{sec:' .. num .. '}'
  -- when the bookmark string differs from the heading tex (inline code, math, \\secref, spaces between Japanese and Latin), give it with \\texorpdfstring
  if bm ~= title then title = '\\texorpdfstring{' .. title .. '}{' .. bm .. '}' end
  return pandoc.RawBlock('latex', pre .. '\\' .. cmd .. '{' .. title .. '}' .. lab)
end

-- ---------- title and table of contents (model spec 4.1) ----------
-- the md heading "## Contents" and the bullet list right after it are not output. \\tableofcontents goes in their place.
local function drop_md_toc(blocks)
  for i, b in ipairs(blocks) do
    if b.t == 'Header' and b.level == 2 and stringify(b.content) == 'Contents' then
      blocks[i] = pandoc.RawBlock('latex', '\\tableofcontents')
      if blocks[i + 1] and blocks[i + 1].t == 'BulletList' then blocks:remove(i + 1) end
      io.stderr:write('[hf_filter] md heading "## Contents" replaced by \\tableofcontents\n')
      return blocks
    end
  end
  return blocks
end

-- turn the leading level-1 heading and the bullet list right after it into the title page (called after pass 2)
local function title_page(blocks)
  local h, l = blocks[1], blocks[2]
  if h and h.t == 'Header' and h.level == 1 and l and l.t == 'BulletList' then
    blocks[1] = pandoc.RawBlock('latex', '\\begin{hftitlepage}{' .. tex_of({ pandoc.Plain(h.content) }) .. '}\n'
      .. tex_of({ l }) .. '\n\\end{hftitlepage}')
    blocks:remove(2)
  end
  return blocks
end

-- ---------- landscape pages ----------
-- choose elements to set on landscape pages. Returns the landscape mode (nil = portrait).
--   tables: 'wrap' (wrapping) if 8 or more columns, or if the sum of minimum widths (9pt) exceeds LW.
--   code blocks: 'code' if the portrait R10 font size is below CFS_LAND.
local function wants_landscape(b, chap)
  if b.t == 'Table' then
    local nc = #pandoc.utils.to_simple_table(b).headers
    if nc >= 8 or min_total(list_of(b.attributes['hfmin']), TFS) > LW then return 'wrap' end
  elseif b.t == 'CodeBlock' then
    if math.min(CFS_MAX, (LW - 13) / (0.5 * code_maxw(b.text))) < CFS_LAND then return 'code' end
  end
  return nil
end

-- decide the landscape ranges (before pass 3, on the list of top-level elements).
--   range per element: the element, the run of paragraphs right before it, and the heading (### or deeper) above that run.
--   if that heading is again preceded by a run of paragraphs with a shallower heading (### or deeper) above, extend to it (repeat).
--   if the run of paragraphs is not preceded by a heading, the range is the element alone.
--   adjacent ranges are merged into one landscape environment, with \\Needspace* before the second and later ranges
--   (estimated height for the heading, paragraphs and first rows of the table to share a page).
local function landscape_groups(blocks)
  local chap, groups = nil, {}
  for i, b in ipairs(blocks) do
    if b.t == 'Header' and b.level == 2 then chap = b.attributes['hfnum'] end
    local mode = wants_landscape(b, chap)
    if mode then
      b.attributes['hfland'] = mode
      blocks[i] = b
      local s, lvl = i, 99
      while true do
        local k = s - 1
        while k >= 1 and (blocks[k].t == 'Para' or blocks[k].t == 'Plain') do k = k - 1 end
        if k >= 1 and blocks[k].t == 'Header' and blocks[k].level > 2 and blocks[k].level < lvl then
          s, lvl = k, blocks[k].level
        else break end
      end
      -- estimated height needed at the start of the range (pt)
      local need = 0
      for k = s, i - 1 do
        if blocks[k].t == 'Header' then need = need + 36
        else need = need + 15 * math.ceil(dispwidth(stringify(blocks[k])) * 5 / LANDW) end
      end
      if b.t == 'Table' then
        local fs = mode == 'nowrap' and land_fontsize(list_of(b.attributes['hfnat']), LANDW + LANDEXT)
                   or land_wrap_fontsize(list_of(b.attributes['hfmin']))
        local nrow = #pandoc.utils.to_simple_table(b).rows
        need = need + 8 + (math.min(3, nrow) + 1) * (fs * 13.2 / TFS + 3.25)
      else
        need = need + 18 + 3 * CFS_MAX * 1.34
      end
      -- report of the range: headings and paragraphs (number of paragraphs and display width), the element
      local desc = {}
      for k = s, i - 1 do
        if blocks[k].t == 'Header' then desc[#desc + 1] = string.rep('#', blocks[k].level) .. ' ' .. stringify(blocks[k].content)
        else desc[#desc + 1] = 'para(' .. dispwidth(stringify(blocks[k])) .. ')' end
      end
      local what = b.t == 'Table' and ('table ' .. #pandoc.utils.to_simple_table(b).headers .. ' cols: '
        .. stringify(pandoc.utils.to_simple_table(b).headers[1])) or ('code block ' .. code_maxw(b.text) .. ' cols')
      io.stderr:write('[hf_filter] landscape range: ' .. table.concat(desc, ' | ') .. ' | ' .. what .. ' (' .. mode .. ')\n')
      local last = groups[#groups]
      if last and last.e == s - 1 then
        last.e = i; last.items[#last.items + 1] = { s = s, need = need }
      else
        groups[#groups + 1] = { s = s, e = i, items = { { s = s, need = need } } }
      end
    end
  end
  return groups
end

local function apply_landscape(blocks, groups)
  local nitem = 0
  for g = #groups, 1, -1 do
    local G = groups[g]
    blocks:insert(G.e + 1, pandoc.RawBlock('latex', '\\end{hflandscape}'))
    for k = #G.items, 2, -1 do
      blocks:insert(G.items[k].s, pandoc.RawBlock('latex', string.format('\\Needspace*{%.0fpt}', G.items[k].need)))
    end
    blocks:insert(G.s, pandoc.RawBlock('latex', '\\begin{hflandscape}'))
    nitem = nitem + #G.items
  end
  io.stderr:write(string.format('[hf_filter] landscape: %d environment(s), %d element(s)\n', #groups, nitem))
  return blocks
end

function Pandoc(doc)
  doc.blocks = drop_md_toc(doc.blocks)
  doc = doc:walk { Header = strip_number, Table = measure }
  doc = doc:walk { Blocks = attach_code_src }
  doc = doc:walk {
    traverse = 'topdown',
    Header = function(h)
      lastpath = nil
      in_header = true
      local h2 = h:walk { traverse = 'topdown', Inlines = inl_fn }
      in_header = false
      return h2, false
    end,
    Table = function(t)
      in_table = true
      local t2 = t:walk { Inlines = inl_fn }
      in_table = false
      return t2, false
    end,
    Div = function(d)
      if not d.classes:includes('hfcodesrc') then return nil end
      in_codesrc = true
      local d2 = d:walk { traverse = 'topdown', Inlines = inl_fn }
      in_codesrc = false
      return d2, false
    end,
    Inlines = inl_fn,
  }
  local blocks = doc.blocks
  local groups = landscape_groups(blocks)
  doc.blocks = blocks
  -- a Div of class hfcodesrc is replaced by its single Plain (the number of top-level elements does not change,
  -- so the positions found by landscape_groups stay valid)
  doc = doc:walk { Table = render_table, CodeBlock = render_code, Header = render_header,
    Div = function(d) if d.classes:includes('hfcodesrc') then return d.content end end }
  doc.blocks = title_page(apply_landscape(doc.blocks, groups))
  io.stderr:write(string.format('[hf_filter] provenance refs: %d (linked %d), parenthesized groups: %d, tables using margin area: %d\n',
    nprov, nlinked, ngroup, ntab_wide))
  local ur = {}
  for k, v in pairs(nunres) do ur[#ur + 1] = k .. ' ' .. v end
  table.sort(ur)
  io.stderr:write(string.format('[hf_filter] HF_REPO_ROOT: %s; not linked: %s; linked outside ROOT: %d\n', REPO or '(not set)', table.concat(ur, ', '), noutside))
  io.stderr:write(string.format('[hf_filter] provenance without backquotes: %d (mixed, not converted: %d), code block provenance: %d, tag spans: %d (no closing parenthesis: %d)\n',
    nbare, nbare_mixed, ncodesrc, ntagspan, ntagopen_fail))
  return doc
end
