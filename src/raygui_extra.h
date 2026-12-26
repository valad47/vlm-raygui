// raygui functions that generator.luau cannot bind from the prototype alone

// Copy of the string at n that raygui can edit, at least `size` bytes
static char *arg_editable(lua_State *L, int n, long long size) {
    size_t len;
    const char *text = luaL_checklstring(L, n, &len);
    if(size < 1 || size > INT_MAX) luaL_error(L, "text size must be positive");
    char *copy = lua_newuserdata(L, (size > len ? size : len) + 1);
    memset(copy, 0, (size > len ? size : len) + 1);
    memcpy(copy, text, len);
    if(len >= size) copy[size - 1] = 0;
    return copy;
}

// GuiTextBox(bounds, text, textSize, editMode) returns result, text
int vlm_GuiTextBox(lua_State *L) {
    begin_call(L, 4);
    Rectangle bounds;
    arg_table(L, 1, &T_Rectangle, &bounds);
    int size = arg_integer(L, 3);
    char *text = arg_editable(L, 2, size);
    lua_pushinteger(L, GuiTextBox(bounds, text, size, luaL_checkboolean(L, 4)));
    lua_pushstring(L, text);
    return 2;
}

// GuiTextInputBox(bounds, title, message, buttons, text, textMaxSize, secretViewActive)
// returns result, text, secretViewActive
int vlm_GuiTextInputBox(lua_State *L) {
    begin_call(L, 7);
    Rectangle bounds;
    arg_table(L, 1, &T_Rectangle, &bounds);
    int size = arg_integer(L, 6);
    char *text = arg_editable(L, 5, size);
    bool has_secret = !lua_isnil(L, 7);
    bool secret = has_secret && luaL_checkboolean(L, 7);
    lua_pushinteger(L, GuiTextInputBox(bounds, arg_string_or_nil(L, 2), arg_string_or_nil(L, 3),
        luaL_checkstring(L, 4), text, size, has_secret ? &secret : NULL));
    lua_pushstring(L, text);
    if(has_secret) lua_pushboolean(L, secret);
    else lua_pushnil(L);
    return 3;
}

// Returns an array of icon names, nil when they were not loaded
int vlm_GuiLoadIcons(lua_State *L) {
    begin_call(L, 2);
    const char *file = luaL_checkstring(L, 1);
    // the count is only in the file header: "rGI ", version, reserved, icon count
    short header[5] = {0};
    FILE *fd = fopen(file, "rb");
    if(fd) {
        if(fread(header, sizeof(short), 5, fd) != 5) header[4] = 0;
        fclose(fd);
    }
    if(header[4] < 0 || header[4] > RAYGUI_ICON_MAX_ICONS) luaL_argerror(L, 1, "too many icons in the file");
    char **names = GuiLoadIcons(file, luaL_checkboolean(L, 2));
    if(!names) return 0;
    lua_createtable(L, header[4], 0);
    for(int i = 0; i < header[4]; i++) {
        lua_pushlstring(L, names[i], strnlen(names[i], RAYGUI_ICON_MAX_NAME_LENGTH));
        lua_rawseti(L, -2, i + 1);
        RAYGUI_FREE(names[i]);
    }
    RAYGUI_FREE(names);
    return 1;
}
