param(
    [Parameter()]
    [ValidateSet('RelWithDebInfo', 'Debug', 'Release')]
    [string]$Configuration = 'RelWithDebInfo',

    [Parameter()]
    [switch]$SkipAnalysis,

    [Parameter()]
    [switch]$CleanConfigure,

    [Parameter()]
    [string]$RetailInstallRoot = 'C:\Program Files (x86)\Microsoft Games\Age of Empires II',

    [Parameter()]
    [switch]$SkipRetailData
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $repo 'build\windows-msvc-x86'
$vcvars = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$ninja = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe'

if (-not (Test-Path -LiteralPath $vcvars)) {
    throw "Visual Studio vcvarsall.bat was not found at $vcvars"
}
if (-not (Test-Path -LiteralPath $ninja)) {
    throw "Visual Studio's Ninja was not found at $ninja"
}

# Bind the inventory to the interpreter that carries pefile and capstone.
$python = (Get-Command python -ErrorAction Stop).Source
& $python -c "import pefile, capstone" | Out-Null
if ($LASTEXITCODE -ne 0) {
    throw "The selected Python interpreter ($python) is missing pefile or capstone."
}

if ($CleanConfigure -and (Test-Path -LiteralPath $buildDir)) {
    Remove-Item -LiteralPath $buildDir -Recurse -Force
}

$pythonOption = "-DPython3_EXECUTABLE=`"$python`""
$configurationOption = "-DCMAKE_BUILD_TYPE=$Configuration"
$targets = @()
if (-not $SkipAnalysis) {
    $targets += 'pc_inventory'
    $targets += 'pc_reference_verification'
}
$targets += 'aoe2_native_test_corpus'
$targets += 'aoe2_generic_reconstruction'
$targets += 'aoe2_pc_promoted'
$targets += 'aoe2_pc_render_test'
$targets += 'aoe2_pc_loader_test'
$targets += 'aoe2_pc_loader_retail_test'
$targets += 'aoe2_pc_edge_loader_test'
$targets += 'aoe2_pc_cleanup_test'
$targets += 'aoe2_pc_dynamic_slp_test'
$targets += 'aoe2_pc_dynamic_slp_destructor_test'
$targets += 'aoe2_pc_memory_helper_test'
$targets += 'aoe2_pc_render_manager_destroy_test'
$targets += 'aoe2_pc_game_world_accessors_test'
$targets += 'aoe2_pc_shared_base_registry_transition_test'
$targets += 'aoe2_pc_one_button_tech_tree_command_test'
$targets += 'aoe2_pc_one_button_tech_tree_state_test'
$targets += 'aoe2_pc_game_session_performance_test'
$targets += 'aoe2_pc_ai_object_identity_test'
$targets += 'aoe2_pc_conai_object_helpers_test'
$targets += 'aoe2_pc_conai_component_serialize_test'
$targets += 'aoe2_pc_conai_plan_helpers_test'
$targets += 'aoe2_pc_conai_query_methods_test'
$targets += 'aoe2_pc_conai_plan_loader_test'
$targets += 'aoe2_pc_conai_position_lookup_test'
$targets += 'aoe2_pc_build_ai_constructors_test'
$targets += 'aoe2_pc_sub_list_lifecycle_test'
$targets += 'aoe2_pc_sub_list_collection_test'
$targets += 'aoe2_pc_sub_list_targets_test'
$targets += 'aoe2_pc_sub_list_master_notification_test'
$targets += 'aoe2_pc_sub_list_action_name_accessors_test'
$targets += 'aoe2_pc_sub_list_target_resolvers_constructors_test'
$targets += 'aoe2_pc_sub_list_move_wait_selector_test'
$targets += 'aoe2_pc_sub_list_action_setter_test'
$targets += 'aoe2_pc_sub_list_action_processor_test'
$targetArgs = ($targets | ForEach-Object { '--target'; $_ }) -join ' '

$command = "`"$vcvars`" x86 && cmake -S `"$repo`" -B `"$buildDir`" -G Ninja $pythonOption $configurationOption -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_MAKE_PROGRAM=`"$ninja`" && cmake --build `"$buildDir`" --config $Configuration $targetArgs && ctest --test-dir `"$buildDir`" -C $Configuration -R `"^(aoe2_pc_render_tests|aoe2_pc_loader_tests|aoe2_pc_edge_loader_tests|aoe2_pc_cleanup_tests|aoe2_pc_dynamic_slp_tests|aoe2_pc_dynamic_slp_destructor_tests|aoe2_pc_memory_helper_tests|aoe2_pc_render_manager_destroy_tests|aoe2_pc_game_world_accessors_tests|aoe2_pc_shared_base_registry_transition_tests|aoe2_pc_one_button_tech_tree_command_tests|aoe2_pc_one_button_tech_tree_state_tests|aoe2_pc_game_session_performance_tests|aoe2_pc_ai_object_identity_tests|aoe2_pc_conai_object_helpers_tests|aoe2_pc_conai_component_serialize_tests|aoe2_pc_conai_plan_helpers_tests|aoe2_pc_conai_query_methods_tests|aoe2_pc_conai_plan_loader_tests|aoe2_pc_conai_position_lookup_tests|aoe2_pc_build_ai_constructors_tests|aoe2_pc_sub_list_lifecycle_tests|aoe2_pc_sub_list_collection_tests|aoe2_pc_sub_list_targets_tests|aoe2_pc_sub_list_master_notification_tests|aoe2_pc_sub_list_action_name_accessors_tests|aoe2_pc_sub_list_target_resolvers_constructors_tests|aoe2_pc_sub_list_move_wait_selector_tests|aoe2_pc_sub_list_action_setter_tests|aoe2_pc_sub_list_action_processor_tests)$`" --output-on-failure"
& cmd.exe /s /c $command
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

if (-not $SkipRetailData) {
    $retailTest = Join-Path $buildDir 'aoe2_pc_loader_retail_test.exe'
    if (-not (Test-Path -LiteralPath $retailTest)) {
        throw "The retail loader test executable was not found at $retailTest."
    }
    if (-not (Test-Path -LiteralPath (Join-Path $RetailInstallRoot 'Data'))) {
        throw "The retail data directory was not found under $RetailInstallRoot."
    }

    & $retailTest $RetailInstallRoot
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }

    $edgeTest = Join-Path $buildDir 'aoe2_pc_edge_loader_test.exe'
    if (-not (Test-Path -LiteralPath $edgeTest)) {
        throw "The edge loader test executable was not found at $edgeTest."
    }
    & $edgeTest $RetailInstallRoot
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

Write-Host "Completed MSVC x86 reconstruction build: $buildDir"
