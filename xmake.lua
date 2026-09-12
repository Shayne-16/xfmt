add_rules("mode.release","mode.debug")
add_rules("plugin.compile_commands.autoupdate")

set_languages("c11")

add_includedirs("include")

target("xfmt")
    set_kind("static")
    add_files("src/*.c")
    add_includedirs("include",{public = true})
    set_targetdir("$(builddir)")
target_end()

target("test_xfmt")
    set_kind("binary")
    add_files("test/test.c")
    add_deps("xfmt")
    add_includedirs("include")
    set_targetdir("$(builddir)")

    after_build(function (target)
        os.execv(target:targetfile())
    end)
target_end()

target("xfmt-example")
    set_kind("binary")
    add_files("test/example.c")
    add_deps("xfmt")
    add_includedirs("include")
    set_targetdir("$(builddir)")
    
    after_build(function (target)
        print("Run Example!(See test/example.c)\n")
        os.execv(target:targetfile())
    end)
target_end()
task("install")
    on_run(function()
        local installdir = "/usr/local"
        os.cp("include/*.h",path.join(installdir,"include"))
        os.cp(path.join("$(builddir)","libxfmt.a"),path.join(installdir,"lib"))
        print("Installed at "..installdir)
    end)
    set_menu({
        usage = "xmake install",
        description = "Install xfmt headers and library"
    })
task_end()
