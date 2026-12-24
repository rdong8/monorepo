"""Generates tablegen_compile_commands.yml."""

load("@bazel_skylib//lib:paths.bzl", "paths")
load("@llvm-project//mlir:tblgen.bzl", "TdInfo")

TableGenCompileCommandsInfo = provider(
    doc = "Collects TableGen compilation database entries across gentbl_rule targets.",
    fields = {
        "entries": "depset of formatted YAML entry strings using __WORKSPACE_ROOT__ placeholders.",
    },
)

def _resolve_includes(ctx, includes):
    package = ctx.label.package
    workspace_root = ctx.label.workspace_root
    workspace_root = workspace_root if workspace_root else "."

    resolved = []
    for include in includes:
        if paths.is_absolute(include):
            include = include.lstrip("/")
        else:
            include = paths.join(package, include)
        resolved.append(paths.join(workspace_root, include))

    return resolved

def _normalize_path(path):
    return paths.normalize(path).lstrip("./") or "."

def _tablegen_compile_commands_aspect_impl(_target, ctx):
    direct_entries = []

    if ctx.rule.kind == "gentbl_rule":
        td_file = ctx.rule.file.td_file

        dep_includes = [
            dep[TdInfo].transitive_includes
            for dep in ctx.rule.attr.deps
            if TdInfo in dep
        ]

        local_includes = _resolve_includes(ctx, ctx.rule.attr.includes + ["/"]) + [td_file.dirname]
        all_includes = depset(direct = local_includes, transitive = dep_includes).to_list()

        deduped_includes = []
        for include in all_includes:
            normalized = _normalize_path(include)
            if normalized not in deduped_includes:
                deduped_includes.append(normalized)

        placeholder_includes = [
            "__WORKSPACE_ROOT__" if include == "." else "__WORKSPACE_ROOT__/" + include
            for include in deduped_includes
        ]

        entry = "\n".join([
            "--- !FileInfo:",
            "  filepath: __WORKSPACE_ROOT__/" + _normalize_path(td_file.path),
            "  includes: " + ";".join(placeholder_includes),
        ])
        direct_entries.append(entry)

    transitive_entries = []
    for attr_name in ["deps", "srcs", "hdrs", "textual_hdrs"]:
        if hasattr(ctx.rule.attr, attr_name):
            attr_val = getattr(ctx.rule.attr, attr_name)
            if type(attr_val) == "list":
                for dep in attr_val:
                    if TableGenCompileCommandsInfo in dep:
                        transitive_entries.append(dep[TableGenCompileCommandsInfo].entries)

    return [
        TableGenCompileCommandsInfo(
            entries = depset(direct = direct_entries, transitive = transitive_entries),
        ),
    ]

_tablegen_compile_commands_aspect = aspect(
    implementation = _tablegen_compile_commands_aspect_impl,
    attr_aspects = ["deps", "srcs", "hdrs", "textual_hdrs"],
    apply_to_generating_rules = True,
)

def _tablegen_compile_commands_impl(ctx):
    entries = depset(
        transitive = [
            target[TableGenCompileCommandsInfo].entries
            for target in ctx.attr.targets
            if TableGenCompileCommandsInfo in target
        ],
    ).to_list()

    template = ctx.actions.declare_file(ctx.label.name + ".yml.tmpl")
    ctx.actions.write(
        output = template,
        content = "\n".join(sorted(entries)) + ("\n" if entries else ""),
    )

    runner = ctx.actions.declare_file(ctx.label.name + ".fish")
    ctx.actions.write(
        output = runner,
        content = "\n".join([
            "#!/usr/bin/env fish",
            "argparse 'o/output=' -- $argv",
            "or exit 1",
            "",
            'set -l output_path (test -n "$_flag_output"; and echo "$_flag_output"; or echo "$BUILD_WORKSPACE_DIRECTORY/tablegen_compile_commands.yml")',
            'set -l template_path "$PWD/' + template.short_path + '"',
            "",
            'string replace -a "__WORKSPACE_ROOT__" "$BUILD_WORKSPACE_DIRECTORY" < "$template_path" > "$output_path"',
            'echo "Wrote $output_path"',
        ]) + "\n",
        is_executable = True,
    )

    return [
        DefaultInfo(
            executable = runner,
            files = depset([template]),
            runfiles = ctx.runfiles(files = [template]),
        ),
    ]

tablegen_compile_commands = rule(
    doc = "Generates tablegen_compile_commands.yml for the given targets via a Starlark aspect.",
    implementation = _tablegen_compile_commands_impl,
    executable = True,
    attrs = {
        "targets": attr.label_list(
            mandatory = True,
            aspects = [_tablegen_compile_commands_aspect],
            doc = "Targets to traverse for gentbl_rule invocations.",
        ),
    },
)
