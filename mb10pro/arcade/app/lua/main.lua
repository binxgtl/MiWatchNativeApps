local lvgl = require("lvgl")
local module = "mb10p_arcade"
local assets = {
    "arc_chess.png", "arc_blocks.png", "arc_runner.png", "arc_saltflat.png",
    "arc_stride0.png", "arc_stride1.png", "arc_takeoff.png", "arc_rock0.png", "arc_rock1.png",
    "arc_bk.png", "arc_bq.png", "arc_br.png", "arc_bb.png", "arc_bn.png", "arc_bp.png",
    "arc_wk.png", "arc_wq.png", "arc_wr.png", "arc_wb.png", "arc_wn.png", "arc_wp.png",
    module .. ".elf",
}

local root = lvgl.Object(nil, {
    w = 336, h = 480, bg_color = 0x101522, bg_opa = lvgl.OPA(100),
    border_width = 0, pad_all = 0,
})
root:clear_flag(lvgl.FLAG.SCROLLABLE)
root:add_flag(lvgl.FLAG.EVENT_BUBBLE)
local function label(parent, text, size, color, alignment)
    return lvgl.Label(parent, {
        text = text, width = 310, text_color = color, align = alignment,
        text_font = lvgl.Font("MiSans-Demibold", size, "normal"),
    })
end
label(root, "WRIST ARCADE", 34, 0xA0E6D3, {type = lvgl.ALIGN.TOP_MID, x_ofs = 0, y_ofs = 52})
label(root, "Chess  /  Mosaic  /  Dino Hop", 20, 0xEBF2F7,
      {type = lvgl.ALIGN.TOP_MID, x_ofs = 0, y_ofs = 126})
local button = lvgl.Object(root, {
    w = 284, h = 75, radius = 14, bg_color = 0x235777, bg_opa = lvgl.OPA(100),
    align = {type = lvgl.ALIGN.CENTER, x_ofs = 0, y_ofs = -4},
})
button:clear_flag(lvgl.FLAG.SCROLLABLE)
button:add_flag(lvgl.FLAG.CLICKABLE)
button:add_flag(lvgl.FLAG.EVENT_BUBBLE)
lvgl.Label(button, {
    text = "INSTALL ALL 3", text_color = 0xFFFFFF, align = lvgl.ALIGN.CENTER,
    text_font = lvgl.Font("MiSans-Demibold", 25, "normal"),
})
local status = label(root, "Revision 2  /  3.201.026", 21, 0xBFD9FF,
                     {type = lvgl.ALIGN.TOP_MID, x_ofs = 0, y_ofs = 304})

local function run(cmd)
    local ok = os.execute(cmd)
    return ok == true or ok == 0
end

local function read_command(cmd, path, mode)
    local f = io.open(path, "w")
    if not f then return nil end
    f:close()
    if not run(cmd .. " > " .. path) then return nil end
    f = io.open(path, "r")
    if not f then return nil end
    local value = f:read(mode)
    f:close()
    return value
end

local function same_file(src, dst)
    local a = io.open(src, "rb")
    local b = io.open(dst, "rb")
    local bytes = 0
    if a and b then
        while true do
            local chunk = a:read(2048)
            if chunk ~= b:read(2048) then bytes = 0; break end
            if not chunk then break end
            bytes = bytes + #chunk
        end
    end
    if a then a:close() end
    if b then b:close() end
    return bytes > 0
end

local function copy_asset(name)
    local src, dst = SCRIPT_PATH .. name, "/data/" .. name
    if same_file(src, dst) then return true end
    -- Refuse paths that could be misinterpreted by the band shell.
    if not src:match("^/[%w_./%-]+$") then return false end
    return run("cp " .. src .. " " .. dst) and same_file(src, dst)
end

local function is_loaded()
    local result = read_command("lsmod", "/tmp/mb10p_arcade_lsmod", "*a")
    if not result or not result:find("NEXPORTS", 1, true) then return nil end
    for line in result:gmatch("[^\r\n]+") do
        if line:match("^%s*(%S+)") == module then return true end
    end
    return false
end

local attempted = false
local function install()
    local fw = read_command("getprop ro.build.version", "/tmp/mb10p_arcade_fw", "*l")
    if not fw or fw:match("^%s*(.-)%s*$") ~= "3.201.026" then
        return "Firmware must be 3.201.026"
    end
    local loaded = is_loaded()
    if loaded == nil then return "Cannot verify loaded modules" end
    if loaded then return "Already loaded this boot.\nCheck the launcher." end
    if attempted then return "Restart the band before retrying." end
    for _, name in ipairs(assets) do
        if not copy_asset(name) then return "Copy check failed\n" .. name end
    end
    attempted = true
    if not run("insmod /data/" .. module .. ".elf " .. module) or is_loaded() ~= true then
        return "Module load unverified.\nRestart before retrying."
    end
    return "Module loaded.\nWait 1 sec, then open apps."
end

button:onClicked(function()
    local ok, message = pcall(install)
    status:set { text = ok and message or "Installer error. Check firmware." }
end)
