local map = ...

function map:on_started()

  local lang = sol.main.get_os_language()

  assert(lang == nil or type(lang) == "string",
    "get_os_language() must return a string or nil, got: " .. type(lang))

  if lang ~= nil then
    -- Must match "xx" / "xxx" or "xx_YY" / "xxx_YY" (ISO 639 + optional ISO 3166)
    assert(lang:match("^%l%l%l?$") or lang:match("^%l%l%l?_%u%u$"),
      "get_os_language() returned an invalid locale format: '" .. lang .. "'")
  end

  sol.main.exit()
end
