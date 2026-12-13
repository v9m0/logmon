local ALERT_STATUS   = 500
local WARN_STATUS    = 400
local BURST          = 3
local HIDE_STATIC    = true

local SUSPICIOUS = {
    "/admin",
    "/wp%-login",
    "/%.env",
    "/phpmyadmin",
    "/%.git",
}

local function is_static(path)
    return path:match("%.css$") or path:match("%.js$")
        or path:match("%.png$") or path:match("%.jpg$") or path:match("%.ico$")
end

local function suspicious(path)
    for _, pattern in ipairs(SUSPICIOUS) do
        if path:lower():match(pattern) then
            return true
        end
    end
    return false
end

return {
    name = "HTTP access log",

    handle = function(line)
        local ip, method, path, status =
            line:match('^(%S+) %S+ %S+ %[[^%]]+%] "(%S+) (%S+) [^"]*" (%d%d%d)')

        if not ip then
            return nil
        end

        status = tonumber(status)

        if suspicious(path) then
            local n = host.count("scan:" .. ip)
            return "alert",
                string.format("%s пробует %s (попытка %d)", ip, path, n)
        end

        if status >= ALERT_STATUS then

            local n = host.count("err:" .. ip)
            if n >= BURST then
                return "alert",
                    string.format("%s — уже %d ошибок подряд, последняя %d на %s",
                                  ip, n, status, path)
            end
            return "alert", string.format("%s %d %s %s", ip, status, method, path)
        end

        if status >= WARN_STATUS then
            return "warn", string.format("%s %d %s %s", ip, status, method, path)
        end

        if HIDE_STATIC and is_static(path) then
            return nil
        end

        return "info", string.format("%s %d %s %s", ip, status, method, path)
    end,
}
