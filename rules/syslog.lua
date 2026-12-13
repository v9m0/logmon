local ALERT_WORDS = { "error", "fail", "panic", "fatal", "refused", "denied" }
local WARN_WORDS  = { "warn", "retry", "timeout", "slow" }

local function contains_any(haystack, words)
    for _, w in ipairs(words) do
        if haystack:find(w, 1, true) then
            return w
        end
    end
    return nil
end

return {
    name = "ключевые слова",

    handle = function(line)
        local lowered = line:lower()

        local hit = contains_any(lowered, ALERT_WORDS)
        if hit then
            local n = host.count("alert:" .. hit)
            return "alert", string.format("[%s #%d] %s", hit, n, line)
        end

        hit = contains_any(lowered, WARN_WORDS)
        if hit then
            return "warn", line
        end

        return nil
    end,
}
