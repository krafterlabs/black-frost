import shutil
import subprocess

import machine
import project


def generate(config, target):
    machine.submodules()
    name = project.output_name(config, target)
    wrapper = ["emcmake"] if target == "web" else []
    project.run(
        *wrapper,
        "cmake",
        "--preset",
        f"bfrost-{config}",
        "-B",
        project.ROOT / "bin-int" / name,
        f"-DBFROST_OUTPUT={project.ROOT / 'bin' / name}",
        "-DCMAKE_MESSAGE_LOG_LEVEL=ERROR",
        env=project.environment(),
        stdout=subprocess.DEVNULL,
    )
    editor = project.ROOT / "bin-int" / "editor" / target
    editor.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(
        project.ROOT / "bin-int" / name / "compile_commands.json",
        editor / "compile_commands.json",
    )
    return name


def compile_code(config, target):
    name = generate(config, target)
    project.run(
        "cmake",
        "--build",
        project.ROOT / "bin-int" / name,
        "--target",
        "all",
        "all_verify_interface_header_sets",
        "--",
        "--quiet",
        env=project.environment(),
    )
    print(f"built bin/{name}/", flush=True)
    return name


def build(config, target, tests=False):
    print(f"building {config} for {target}", flush=True)
    name = compile_code(config, target)
    if not tests:
        return name
    log = project.ROOT / "bin-int" / name / "test.log"
    with log.open("w") as out:
        result = subprocess.run(
            [
                "ctest",
                "--test-dir",
                str(log.parent),
                "--parallel",
                "8",
                "--output-on-failure",
                "--no-tests=error",
            ],
            stdout=out,
            stderr=subprocess.STDOUT,
            env=project.environment(),
        )
    text = log.read_text(errors="replace")
    if result.returncode:
        print(text)
        project.fail(f"tests failed, full log in {log.relative_to(project.ROOT)}")
    print(
        f"{name}: {next(line for line in text.splitlines() if 'tests passed' in line)}",
        flush=True,
    )
    return name


def package_engine(config, prefix):
    name = compile_code(config, "mac")
    project.run(
        "cmake", "--install", project.ROOT / "bin-int" / name, "--prefix", prefix / config, stdout=subprocess.DEVNULL
    )


def build_tool(config, prefix, tests=False):
    source = project.ROOT / "bin-int" / "tooling" / "project"
    source.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(project.ROOT / "cmake" / "game" / "tool.cmake", source / "CMakeLists.txt")
    output = project.ROOT / "bin-int" / "tooling" / config
    project.run(
        "cmake",
        "-G",
        "Ninja",
        "-S",
        source,
        "-B",
        output,
        f"-Dbfrost_DIR={prefix / config / 'lib' / 'cmake' / 'bfrost'}",
        f"-DBFROST_SOURCE={project.ROOT}",
        f"-DCMAKE_BUILD_TYPE={'Debug' if config == 'debug' else 'Release'}",
        "-DCMAKE_MESSAGE_LOG_LEVEL=ERROR",
        stdout=subprocess.DEVNULL,
    )
    project.run("cmake", "--build", output, "--", "--quiet")
    if tests:
        project.run("ctest", "--test-dir", output, "--output-on-failure", "--no-tests=error")
    project.run("cmake", "--install", output, "--prefix", prefix, stdout=subprocess.DEVNULL)
    print(f"built the {config} tool", flush=True)


def install():
    prefix = project.ROOT / "build" / "sdk"
    for config in project.CONFIGS:
        package_engine(config, prefix)
    build_tool("release", prefix)
    print(f"installed to {prefix.relative_to(project.ROOT)}/")


def clean():
    present = [name for name in project.OUTPUTS if (project.ROOT / name).is_dir()]
    if not present:
        return
    if not shutil.which("trash"):
        project.fail(f"no trash command here, remove these yourself: {' '.join(present)}")
    project.run("trash", *present)
    print(f"moved to the Trash: {' '.join(present)}")
