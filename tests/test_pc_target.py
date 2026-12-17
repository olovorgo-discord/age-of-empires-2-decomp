from __future__ import annotations

import re
import subprocess
from pathlib import Path

import pytest
import yaml

PROJECT_ROOT = Path(__file__).resolve().parents[1]
VERSION = "AGE2_X1_1_0C_EN"
ORIGINALS = PROJECT_ROOT / "orig" / VERSION
REFERENCE_FILES = (
    ORIGINALS / "age2_x1.exe",
    ORIGINALS / "age2_x1.icd",
    ORIGINALS / "age2_x1.unwrapped.exe",
)
REQUIRED_REFERENCES = pytest.mark.skipif(
    not all(path.is_file() for path in REFERENCE_FILES),
    reason="the local The Conquerors 1.0c reference binaries are not present",
)


@REQUIRED_REFERENCES
def test_reference_verifier_accepts_the_pinned_local_binaries() -> None:
    result = subprocess.run(
        [
            "python",
            str(PROJECT_ROOT / "tools" / "verify_pc_references.py"),
        ],
        cwd=PROJECT_ROOT,
        check=False,
        capture_output=True,
        text=True,
    )

    assert result.returncode == 0
    assert "All local The Conquerors 1.0c reference binaries match" in result.stdout


def test_pc_configuration_targets_the_readable_game_image() -> None:
    config = yaml.safe_load(
        (PROJECT_ROOT / "config" / VERSION / "config.yml").read_text(encoding="utf-8")
    )

    assert config["target_path"].endswith("age2_x1.unwrapped.exe")
    assert config["retail_loader_path"].endswith("age2_x1.exe")
    assert config["retail_protected_path"].endswith("age2_x1.icd")


def test_pc_checksum_pin_covers_all_three_local_reference_images() -> None:
    checksum_lines = (
        (PROJECT_ROOT / "config" / VERSION / "build.sha1")
        .read_text(encoding="ascii")
        .splitlines()
    )

    assert len(checksum_lines) == 3
    pinned = [line.split() for line in checksum_lines]

    assert pinned[0][0] == "f31b1a6d946d60a811dda90360748531ed48309d"
    assert pinned[1][0] == "a9f78a09d7ae1b3f98b66a752a1dbd5beeb5edd4"
    assert pinned[2][0] == "c95a1e8c8b2ff5865e057ff5ba3cc8f089006894"
    assert pinned[0][1].endswith("age2_x1.unwrapped.exe")
    assert pinned[1][1].endswith("age2_x1.icd")
    assert pinned[2][1].endswith("age2_x1.exe")


def test_inventory_artifact_matches_the_readable_reference_image() -> None:
    manifest_path = PROJECT_ROOT / "artifacts" / "pc" / "manifest.json"
    if not manifest_path.is_file():
        pytest.skip("the generated PC inventory artifact is not present")

    import json

    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))

    assert manifest["sha256"] == "dc237d160e4f556b2202c483ca88ed598a212159984e8fa8ab59a624b674c05e"
    assert manifest["binary"] == "age2_x1.unwrapped.exe"
    assert manifest["entry_point"] == "0x00617522"
    assert manifest["import_count"] == 255
    assert manifest["string_count"] == 22081
    assert manifest["function_candidate_count"] == 4809
    assert manifest["high_confidence_function_count"] == 651
    assert manifest["semantic_function_candidate_count"] == 122
    assert manifest["semantic_anchor_count"] == 122
    assert manifest["semantic_hint_count"] == 174


def test_semantic_anchor_artifact_preserves_first_world_lifecycle_anchor() -> None:
    anchor_path = PROJECT_ROOT / "artifacts" / "pc" / "semantic_anchors.json"
    if not anchor_path.is_file():
        pytest.skip("the generated semantic-anchor artifact is not present")

    import hashlib
    import json

    anchors = json.loads(anchor_path.read_text(encoding="utf-8"))
    assert anchors["candidate_count"] == 122
    assert len(anchors["records"]) == 122

    first = anchors["records"][0]
    assert first["address"] == "0x0040BDF0"
    assert first["end"] == "0x0040C3A0"
    assert first["size"] == 1456
    assert "RGE_Game_World::new_game lifecycle" in first["semantic_hints"]
    assert any("World: new_game" in text for text in first["strings"])

    second = anchors["records"][1]
    assert second["address"] == "0x0040C4D0"
    assert "RGE_Game_World::map_generation lifecycle" in second["semantic_hints"]
    assert "RGE_Game_World::new_game lifecycle" in second["semantic_hints"]

    manifest_path = PROJECT_ROOT / "artifacts" / "pc" / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    assert manifest["semantic_anchor_sha256"] == hashlib.sha256(anchor_path.read_bytes()).hexdigest()


@REQUIRED_REFERENCES
def test_recent_pc_native_grouping_evidence_matches_reference_image() -> None:
    import hashlib

    from capstone import CS_ARCH_X86, CS_MODE_32, Cs

    image_path = ORIGINALS / "age2_x1.unwrapped.exe"
    image = image_path.read_bytes()
    disassembler = Cs(CS_ARCH_X86, CS_MODE_32)

    cases = (
        (
            "dynamic_slp_destructor_4db110_disassembly.txt",
            0x004DB110,
            0x004DB380,
            "F2E109397790C1B2B94311CCFB27DC9C89358214CFCC9D51F2FCB16D2297D1F6",
            241,
        ),
        (
            "dynamic_slp_frame_cleanup_4dc160_disassembly.txt",
            0x004DC160,
            0x004DC660,
            "8F805697ECE03FD4ADF6181110F6E98ADB17502F7348D63EE754CE7796DFE0C5",
            424,
        ),
        (
            "virtual_memory_decommit_543950_disassembly.txt",
            0x005438D0,
            0x00543A00,
            "78A9408C8C98685B04A4D1A286235F5ADD540EC633890E9BEE6EDA428CB5A6D5",
            132,
        ),
        (
            "release_memory_6139b4_disassembly.txt",
            0x006139B4,
            0x006139E4,
            "4EFAC943CAE7433729D123990DAF05531F7621EA88C79A02ED8735A4B16B1078",
            22,
        ),
        (
            "render_manager_deleting_destroy_4187f0_disassembly.txt",
            0x004187F0,
            0x00418810,
            "E5F90BE840392D7AFB27A2AA78CA0719BD12F3658758A2C1803E7C840DECDCAE",
            13,
        ),
        (
            "render_manager_scalar_destroy_418810_disassembly.txt",
            0x00418810,
            0x00418BA0,
            "E0FE12A726A05D368C3807D1666089C7296A1176E55C21F2EE30669FAECC198A",
            274,
        ),
        (
            "node_chain_cleanup_421d00_disassembly.txt",
            0x00421D00,
            0x00421D80,
            "E702E80D61E725DFF8634972D0E29B18A66DAA1762DFF2D45764C749FA8D6034",
            61,
        ),
        (
            "terrain_layer_destructor_422fc0_disassembly.txt",
            0x00422FC0,
            0x00423050,
            "C04C878593368CEDF1BF8B3FDA18803C78BD7C96AF7E72D66B820B8CE3EB123A",
            64,
        ),
        (
            "render_owned_object_pointer_release_4d6e30_disassembly.txt",
            0x004D6E30,
            0x004D6E80,
            "A7E5A7B141383772A2CBC17DAA0992D769795FC52278D8312C5192A822B728C0",
            40,
        ),
        (
            "render_owned_object_destructor_4d70f0_disassembly.txt",
            0x004D70F0,
            0x004D7150,
            "05D3A1EBDA80E90EEE937024833E5E95C02D2516EA5B6864278AD17DF49074B9",
            40,
        ),
        (
            "input_capture_release_562850_disassembly.txt",
            0x00562850,
            0x00562890,
            "BB6C36B9C56B25572DBB7120F3F6DBF6EA7D71D58A5104A836FE665B5B4F2650",
            29,
        ),
        (
            "shared_base_registry_get_active_object_553ea0_disassembly.txt",
            0x00553EA0,
            0x00553EB0,
            "EDFFA6A9AD2A86D361D0A1C1371CD7428D9DEB7C52CE700D1EFF366E73EC882D",
            14,
        ),
        (
            "shared_base_registry_set_active_object_4370b0_disassembly.txt",
            0x004370B0,
            0x004370C0,
            "C527E3808437AF2A5E839F2A88B1A2D17D6A25569E476174E1625A3AB7988B3D",
            9,
        ),
        (
            "shared_base_registry_find_object_5601e0_disassembly.txt",
            0x005601E0,
            0x00560200,
            "B940EE39276662906BB78AB996530EF46F7821D96FC89501B3FCA71B282AB5C1",
            17,
        ),
        (
            "game_world_accessor_a_43e320_disassembly.txt",
            0x0043E320,
            0x0043E370,
            "CC01BA6A0BEEBC0D10AAB5BD5326703100BD4C23C55E9B437ED940A07D054BFF",
            31,
        ),
        (
            "game_world_accessor_b_43e370_disassembly.txt",
            0x0043E370,
            0x0043E3D0,
            "7535E0DE6622736CF596416F61BABBA0336FCA26D11BFC900B0D376CE5296574",
            42,
        ),
        (
            "game_world_subobject_43e3c0_disassembly.txt",
            0x0043E3C0,
            0x0043E3D0,
            "F625D6F144073CA12ED037CCDEC5E36B2A67608D6DA6CB813EE2E6B5D203537C",
            11,
        ),
        (
            "shared_base_name_438f30_disassembly.txt",
            0x00438F30,
            0x00438F40,
            "73A9D9F6200E41975C4A518EDED1B1A7B3B3E14046665B5C8C32FC13E2A14A6B",
            14,
        ),
        (
            "shared_base_registry_remove_560290_disassembly.txt",
            0x00560290,
            0x005602E0,
            "F4044D987DCF62345C2C88BFA0D4C31B0ED7C3C20437C3F7D39F37A2972FEC30",
            35,
        ),
        (
            "shared_base_registry_forget_5602e0_disassembly.txt",
            0x005602E0,
            0x00560320,
            "97DF6D82067AD7F679EB6C742E9E1469589D09E28D154B5F68D0E8D572C843F8",
            31,
        ),
        (
            "shared_base_registry_contains_560570_disassembly.txt",
            0x00560570,
            0x005605A0,
            "B088B8ABC3A170DD5CD3C24143B9EB76A9E1D30B33C01F8E6D4140F22903ADF8",
            22,
        ),
        (
            "shared_base_registry_find_560600_disassembly.txt",
            0x00560600,
            0x005606B0,
            "6B6B7AF900E042EB12D5A9536EC572AF8CC270285F6DA59DAB4307602A85E01E",
            81,
        ),
        (
            "doubly_linked_object_detach_561180_disassembly.txt",
            0x00561180,
            0x005611E0,
            "6D4949B286236CFA9490C78A4E8D3B30F67661D4657054D63B2B2D5C8CD424E5",
            37,
        ),
        (
            "shared_base_registry_select_object_560320_disassembly.txt",
            0x00560320,
            0x00560370,
            "65AD8776B139B3D511FAE759D5F013658712D94539DD21898BAEFFFB17CF007A",
            31,
        ),
        (
            "shared_base_registry_refresh_selection_560490_disassembly.txt",
            0x00560490,
            0x005604C0,
            "D2E5D7DAF5210F35F1010F1D9E0121DA9073B64CE5393DF95F32EC5BB236D754",
            25,
        ),
        (
            "shared_base_registry_delete_object_560510_disassembly.txt",
            0x00560510,
            0x00560570,
            "F00671031F18F3AAAB7D6F2903FF0286897580F3CAA8FA99E2937EE6C22BD236",
            44,
        ),
        (
            "one_button_tech_tree_command_5af0c0_disassembly.txt",
            0x005AF0C0,
            0x005AF120,
            "CCA04DF47A1C8B57BBD866D2C7219A951CC9158FA084BFC546E3E8B9A500AB5E",
            34,
        ),
        (
            "one_button_tech_tree_fallback_51dcb0_disassembly.txt",
            0x0051DCB0,
            0x0051DCC0,
            "DA8BA144E75A66D0069C294448C6DE9ED6A0AD3E5D2DBEA20B96B413D6CB6F97",
            13,
        ),
        (
            "game_session_performance_counters_5e8f70_disassembly.txt",
            0x005E8F70,
            0x005E9000,
            "C21FBDB856C6A1D61C5C842FE7A4C5F01788F8042CB7B4661650E64FD9BE0D12",
            50,
        ),
        (
            "game_session_set_window_text_5e9000_disassembly.txt",
            0x005E9000,
            0x005E9020,
            "845CD9824F0625E21E52431356026D020D4FC620482A9949D315C497D97A7E7E",
            20,
        ),
        (
            "game_session_submit_options_5e9020_disassembly.txt",
            0x005E9020,
            0x005E9040,
            "EF4E371CA4862117BE8B6CCF19D598BE992104AA3775118C2A8BDADE8AF1E456",
            12,
        ),
        (
            "host_options_set_options_5dbbb0_disassembly.txt",
            0x005DBBB0,
            0x005DBC40,
            "29087171CC9488C57DB8F9848871327C11D9CDEE6978B49799895D81509454A9",
            60,
        ),
        (
            "host_options_clear_5dbc60_disassembly.txt",
            0x005DBC60,
            0x005DBC90,
            "A55D7FF14AF95B61A8D443A214CEA9DEEB30B4025A80777BD0836E5FA4F03715",
            22,
        ),
        (
            "technology_tree_catalog_getter_447950_disassembly.txt",
            0x00447950,
            0x00447960,
            "43EA52D207C5EC97A756C1402649F9EB450B9B39C6F1A908CAB2477FED9F35F3",
            11,
        ),
        (
            "technology_tree_catalog_find_58f550_disassembly.txt",
            0x0058F550,
            0x0058F5B0,
            "402ABB24673DE5D643E2BE250A44FA2050E4ED1D652C9643338201441AE4616B",
            46,
        ),
        (
            "technology_tree_query_state4_5d92e0_disassembly.txt",
            0x005D92E0,
            0x005D92F0,
            "9D2E29F7816A49B27176BCB6FCA075ECC4346B4E53399694D1A06A6BCBD288BB",
            6,
        ),
        (
            "technology_tree_state_get_field9b1_5eae80_disassembly.txt",
            0x005EAE80,
            0x005EAE90,
            "3489A3047998895153F73E5305649EFC0F4B83DE819C7890A856F4F9B01A723C",
            10,
        ),
        (
            "technology_tree_state_get_field9b2_5eae90_disassembly.txt",
            0x005EAE90,
            0x005EAEA0,
            "8B86C4450E9590BDBB71B60BDA08D9983AB0A58CCCC622AE16FB29633F26544E",
            10,
        ),
        (
            "technology_tree_state_refresh_gate_5e7380_disassembly.txt",
            0x005E7380,
            0x005E73C0,
            "74F73D23EDDADEBBBFEDFDFE23D99BBE05DCF296202595D73864294C5230BAD3",
            28,
        ),
        (
            "technology_tree_state_update_5e7450_disassembly.txt",
            0x005E7450,
            0x005E74A0,
            "EF2DCD10EB57DA45C59CC2879A4411CA482E2821ED5FB67EB948E824C06A76C2",
            33,
        ),
        (
            "one_button_tech_tree_state_command_5b1960_disassembly.txt",
            0x005B1960,
            0x005B1A50,
            "35A1788DA1391F0431F7E539E08049DA9A299105B6A9B3288E1338F972A0064C",
            79,
        ),
        (
            "shared_base_object_set_field008_4392d0_disassembly.txt",
            0x004392D0,
            0x004392E0,
            "7A5CFDC09810A355C63713540AE122EBD582FCD6B27C3D2E25B50CBEE36696CB",
            9,
        ),
        (
            "shared_base_registry_select_dependency_5606b0_disassembly.txt",
            0x005606B0,
            0x00560710,
            "8D235E8F14249255E0C3D1FF1AB277242F1D09A37B73AB8A923CC09305830CA8",
            37,
        ),
        (
            "shared_base_object_destroy_560f60_disassembly.txt",
            0x00560F60,
            0x00561010,
            "588CA879851627645DC157FCAFD5E5FFD74AE82609FA1616A0A6735A19632B33",
            69,
        ),
        (
            "global_state_setter_576b60_disassembly.txt",
            0x00576B60,
            0x00576B70,
            "30723AA78189B82732D8C906F1A5A50CF74F2AE51143A7F1210DCCB5D6AA0096",
            6,
        ),
        (
            "global_state_setter_576b70_disassembly.txt",
            0x00576B70,
            0x00576B80,
            "1ECD422E20023130F3691B6E14D925C777F6C4431D58FA0CD0F438C80F81B03D",
            6,
        ),
        (
            "conai_component_005fada0_005fb44f_disassembly.txt",
            0x5FADA0,
            0x5FB450,
            "899443A8ADE658D39F10644DDEAAD217649E89A4984C014F4FF76727B3AB298A",
            535,
        ),
        (
            "conai_component_method_005fb450_005fb92f_disassembly.txt",
            0x5FB450,
            0x5FB930,
            "815559DFC6AC5962FEDE16232B7EBEF3C19364E2F30EB7081A019ED8C49FC9E2",
            428,
        ),
        (
            "conai_plan_loader_005fb930_005fbc0f_disassembly.txt",
            0x5FB930,
            0x5FBC10,
            "08785E7E6012D1E63BA9492EBDCA49B751938287912E66EF66F6B28E8DE7EAE4",
            236,
        ),
        (
            "conai_component_plan_helpers_005fbc10_005fbe0f_disassembly.txt",
            0x5FBC10,
            0x5FBE10,
            "302A78D92E1E3C867114F045F076B10F65C0784EA83347D54888D6AC3CD51106",
            156,
        ),
        (
            "conai_query_methods_005fbe10_005fbf6f_disassembly.txt",
            0x5FBE10,
            0x5FBF70,
            "071521642FE8F617121EE80FCC8A7AE20D5AC3792A1309A6B73C4700EACC439F",
            158,
        ),
        (
            "conai_position_lookups_005fbf70_005fc0bf_disassembly.txt",
            0x5FBF70,
            0x5FC0C0,
            "4DB0CFC1BF3E39A38611C214E56F11F739271AAFE1C7737423E36F93597F2EA6",
            145,
        ),
        (
            "conai_derived_object_005fc0c0_005fc30f_disassembly.txt",
            0x5FC0C0,
            0x5FC310,
            "08BED94AEB0D9C8CE82206E7F21C96517543F1B7126D507AA3F31D72415685F2",
            299,
        ),
        (
            "conai_base_object_005fd640_005fd84f_disassembly.txt",
            0x5FD640,
            0x5FD850,
            "596078372C11DCA4D5AEE664F25E839A902DC1DE3E97EF402554695749A2D638",
            288,
        ),
        (
            "build_ai_component_005fc310_005fc44f_disassembly.txt",
            0x5FC310,
            0x5FC450,
            "898AEF76F0A80C76A573BD1F3FEA6D635084F3BAD434EC8FF504BE5A1FFEF002",
            108,
        ),
        (
            "build_ai_list_constructor_005fd350_005fd3bf_disassembly.txt",
            0x5FD350,
            0x5FD3C0,
            "A927297F15EF7FBB41C45B194AA5FCA571AEDF9668FB05ECB9C3C3701083750B",
            28,
        ),
        (
            "sub_list_lifecycle_005fd970_005fdbdf_disassembly.txt",
            0x5FD970,
            0x5FDBE0,
            "8B121BD182EF365F60B4498F1026D4D610407D6055D35990010FEB346541721C",
            252,
        ),
        (
            "sub_list_collection_005fdbe0_005fdddf_disassembly.txt",
            0x5FDBE0,
            0x5FDDE0,
            "9FA3A3EEC77EB2A57096D2E4075364B080C65B513E3CC8285030735843906F75",
            212,
        ),
        (
            "sub_list_targets_005fddf0_005fdf8f_disassembly.txt",
            0x5FDDF0,
            0x5FDF90,
            "BCD3EEDF2E67DDDBCAC4E92C8EAFB1EAC328A7673704FDB40D88F4862209E5BF",
            204,
        ),
        (
            "sub_list_master_notification_005fdf90_005fe06f_disassembly.txt",
            0x5FDF90,
            0x5FE070,
            "F86C4A47F47C8638680C128492ECA580B3A7FF25AABD12344EFA57367E6F6F1E",
            95,
        ),
        (
            "sub_list_action_name_accessors_005fe070_005fe1cf_disassembly.txt",
            0x5FE070,
            0x5FE1D0,
            "DA5D64AF42B4E554FF8066359CBA04375EDB3BEC4AD982C7742623DBFE9F17B3",
            150,
        ),
        (
            "sub_list_target_resolvers_constructors_005fe1d0_005fe27f_disassembly.txt",
            0x5FE1D0,
            0x5FE280,
            "3978D813E561277A8F758D38195E1A1BA80459A566D079A17F443383494AE3E5",
            72,
        ),
        (
            "sub_list_move_wait_selector_005fe280_disassembly.txt",
            0x5FE280,
            0x5FE2D0,
            "F304F9B05C30F81609ACB57C3E987A61AE9C5F99AC93BE3AECF6DDDB925989E6",
            35,
        ),
        (
            "sub_list_action_setter_005fe2d0_disassembly.txt",
            0x5FE2D0,
            0x5FE480,
            "BFB32043161912E8D71D39C47F748A46B08558B28972A633E51FB4649F9A8FA6",
            148,
        ),
        (
            "diplomacy_ai_component_005fa470_005fa5df_disassembly.txt",
            0x5FA470,
            0x5FA5E0,
            "EC3D60E677791CACE6546437B91FD65D14230F9AB161697B565B6C3D6266C1D0",
            139,
        ),
        (
            "emotional_ai_component_005f9fb0_005fa29f_disassembly.txt",
            0x5F9FB0,
            0x5FA2A0,
            "C0C9ACCC7637F5B991D50B94CCCF63514DA86ACD7CD3D8291FA3840C9F1B9E97",
            279,
        ),
        (
            "resource_ai_component_0048a030_0048a11f_disassembly.txt",
            0x0048A030,
            0x0048A120,
            "55BD28E8FD2BD76878E3E42531437F0A07557BE231BDA0374A043C86ADF710B0",
            81,
        ),
        (
            "inf_ai_component_5f6fa0_5f6fff_disassembly.txt",
            0x005F6FA0,
            0x005F7000,
            "B738A3EA7CA058A4CD7B8564360D4D5AF59530327CC88F1930028A359FB003BF",
            40,
        ),
        (
            "trade_ai_component_5f5b90_5f5c3f_disassembly.txt",
            0x005F5B90,
            0x005F5C40,
            "DF472EDA1E71E4FF9D08E9D0B9C4098ABB053237106C0E662D104877F6A4CD0C",
            68,
        ),
        (
            "tactical_ai_component_5f5d90_5f5def_disassembly.txt",
            0x005F5D90,
            0x005F5E20,
            "28CE48602C23CCD58CDE565B7D83F96765088224267ADC44FCED2F78815A05D4",
            60,
        ),
        (
            "strategy_ai_component_5f5df0_5f5e4f_disassembly.txt",
            0x005F5DF0,
            0x005F5E50,
            "1C72709E5EE9DABF21BFC2FBE25F7A41C6389145ECCB14746BB7EC3D95DD1FAC",
            40,
        ),
        (
            "ai_object_identity_5f62a0_5f6300_disassembly.txt",
            0x005F62A0,
            0x005F6310,
            "DC397FF1B3EA145CEAFC8381A6CBBA195FAFEF278B55BF727B3B0904EE88C9EC",
            60,
        ),
        (
            "ai_object_base_constructor_5f6100_5f615f_disassembly.txt",
            0x005F6100,
            0x005F6160,
            "B889DEA88BE1DAE0335B8727A7CE668736C05A496D51A37350B53972BA1AD8A1",
            43,
        ),
        (
            "ai_object_lifecycle_5f6160_5f624f_disassembly.txt",
            0x005F6160,
            0x005F6250,
            "1B04EEC6F2EBF09E10385305354FE62F660CDE292146183581DC8A061AE6B169",
            95,
        ),
        (
            "ai_object_outer_constructor_5f61b0_5f624f_disassembly.txt",
            0x005F61B0,
            0x005F6250,
            "3843DFC5A3D49EC8E96149405F8A9267D75292C90630F7D26B789CE29C0CE104",
            58,
        ),
        (
            "common_ai_history_logging_5f6310_5f6449_disassembly.txt",
            0x005F6310,
            0x005F6449,
            "7E1D2B9DACA5E861141E7528EE15ACC01CBC490B94934609169C1F099C48FC4A",
            108,
        ),
    )

    for filename, start, end, expected_hash, expected_count in cases:
        listing_path = PROJECT_ROOT / "analysis" / filename
        assert listing_path.is_file(), filename

        listing = listing_path.read_text(encoding="utf-8").splitlines()
        assert listing, filename
        assert listing[0].startswith(f"{start:08X}"), filename
        last_address = int(listing[-1].split()[0], 16)
        assert start <= last_address < end, filename

        code = image[start - 0x400000:end - 0x400000]
        assert len(code) == end - start, filename
        assert hashlib.sha256(code).hexdigest().upper() == expected_hash, filename

        instructions = list(disassembler.disasm(code, start))
        assert len(instructions) == expected_count, filename
        assert len(listing) == len(instructions), filename


def test_pc_analysis_documents_limits_and_source_scope() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "PC_TARGET_ANALYSIS.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    assert "90.485 percent" in normalized_analysis
    assert "executed 1,415 build edges" in normalized_analysis
    assert "4,809" in normalized_analysis
    assert "651" in normalized_analysis
    assert "122" in normalized_analysis
    assert "1,238 production reconstruction translation units" in normalized_analysis
    assert "1,256" in normalized_analysis
    assert "44 test units comprise" in normalized_analysis
    assert "All sixty-eight promoted source units" in normalized_analysis
    assert "large static reconstruction corpus" in normalized_analysis


def test_pc_emotional_ai_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "emotional_ai_component_005f9fb0_005fa29f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "752 bytes, 279 instructions",
        "C0C9ACCC7637F5B991D50B94CCCF63514DA86ACD7CD3D8291FA3840C9F1B9E97",
        "0x005F9FB0",
        "0x005FA0F0",
        "0x005FA110",
        "0x005FA280",
        "0x00649344",
        "0x0048A2DA",
        "0x0048A68A",
        "0x0048AA01",
        "RET 8 establishes two four-byte stack arguments",
        "writes `0x31` to all six `+0xF4`-series fields",
        "passes one unchanged stream descriptor to all six helper calls",
        '"Aggressive"',
        '"Compassionate"',
        '"Defensive"',
        '"Friendly"',
        '"Passive"',
        '"Vengeful"',
        "Emotional AI component size of `0x1C0` bytes",
        "The larger retail Emotional AI-derived object beginning at `+0x1C0` is not modeled",
    ):
        assert token in normalized_analysis, token


def test_pc_diplomacy_ai_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "diplomacy_ai_component_005fa470_005fa5df.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "368 bytes, 139 instructions",
        "EC3D60E677791CACE6546437B91FD65D14230F9AB161697B565B6C3D6266C1D0",
        "0x005FA470",
        "0x005FA4E0",
        "0x005FA500",
        "0x005FA5C0",
        "0x00649404",
        "0x0048A2C8",
        "0x0048A678",
        "0x0048AA11",
        "RET 8 establishes two four-byte stack arguments",
        "writes `0x31` to all ten `+0xF4`-series and `+0x11C`-series fields",
        "sets all ten `+0x144`-series bytes to one",
        "performs ten rounds of four-byte, four-byte, and one-byte guarded reads",
        "one unchanged stream descriptor",
        "Diplomacy AI component size of `0x154` bytes",
        "The larger retail Diplomacy AI-derived object beginning at `+0x154` is not modeled",
    ):
        assert token in normalized_analysis, token


def test_pc_conai_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "conai_component_005fada0_005fb44f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "1712 bytes, 535 instructions",
        "899443A8ADE658D39F10644DDEAAD217649E89A4984C014F4FF76727B3AB298A",
        "0x005FADA0",
        "0x005FAEA0",
        "0x005FAEC0",
        "0x005FB3D0",
        "0x006494C4",
        "0x004A60BF",
        "0x004A610F",
        "0x005FAEA3",
        "0x004AA11",
        "RET 8 establishes two four-byte stack arguments",
        "clears +0xF0 and +0x174",
        "two inline 0x80-byte ConAI objects at +0xF4 and +0x178",
        "stores -1.0f at +0x2FC, +0x300, and +0x304",
        "stores -1 at +0x308 and +0x30C and zero at +0x310",
        "writes one terminator byte to +0x1F8",
        "calls first-list cleanup helper 0x005FC0C0 only when +0xF0 is non-null",
        "calls second-list cleanup helper 0x005FC110 unconditionally",
        "promotes both ConAI component constructors",
        "reconstructs its 39 guarded-read call sites",
        "Fixed prologue reads | 8",
        "Each first-list item | 15",
        "Second-list count | 1",
        "Each second-list item | 15",
        "first argument becomes the shared identity object's owner identifier",
        "second argument is the stream descriptor passed to guarded-read helper `0x00542850`",
        "Unsigned text length for `+0x1F8`",
        "That many bytes into `+0x1F8`",
        "`+0x310` is initialized to zero before serialization and is not read",
        "Thirteen four-byte values",
        "Neither item loop bounds the serialized text length",
        "ConAI component size of `0x314` bytes",
    ):
        assert token in normalized_analysis, token


def test_pc_build_ai_constructors_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FC310",
        "0x005FC44F",
        "0x005FD350",
        "0x005FD3BF",
        "0x004A6C40",
        "stores zero at `+0x5C0`",
        "begins clearing at `+0x5C4`",
        "five dwords at `+0x5AC`",
        "error C2607: static assertion failed",
        "0x005FC358",
        "0x005FC4C1",
        "0x005FD640",
        "0x005F61B0",
        "0x0068136C",
        "0x00683CE8",
        "0x00681364",
        "None",
        "Build AI",
        "0x3E9",
        "0x006496A4",
        "0x00649780",
        "320 bytes",
        "Build AI constructor instruction count | 108",
        "898AEF76F0A80C76A573BD1F3FEA6D635084F3BAD434EC8FF504BE5A1FFEF002",
        "112 bytes",
        "Embedded list constructor instruction count | 28",
        "A927297F15EF7FBB41C45B194AA5FCA571AEDF9668FB05ECB9C3C3701083750B",
        "twelve NOP bytes",
        "two NOP bytes",
        "that same first argument as the identity constructor's unread fourth argument",
        "Its second stack argument is not read.",
        "clears `+0x6C`, `+0x70`, `+0x78`, `+0x7C`, `+0x80`, `+0x84`, `+0x88`, `+0x9C`, `+0xA0`",
        "stores `-1` at `+0x74`, `+0x8C`, `+0x90`, `+0x94`, `+0x98`, and `+0xA4`",
        "initializes the embedded list object at `+0x0F0` through `0x005FD350`",
        "leaves the word at `+0x1A0` unchanged",
        "clears `+0x1A4`",
        "four `0x101`-byte text regions",
        "Four `0x101`-byte text regions, holding `\"\"`, `\"None\"`, `\"None\"`, and `\"None\"`",
        "FAIL: 0x005FC310 writes one empty region followed by three retail None regions",
        "`+0x1A8`, then copies the retail `\"None\"` string at `0x00681364` into the remaining three regions at `+0x2A9`, `+0x3AA`, and `+0x4AB`",
        "five dwords at `+0x5AC` through `+0x5BC`",
        "The component size is `0x5C0` bytes",
        "fatal error LNK1120: 2 unresolved externals",
        "The second stack argument of `0x005FC310` is not read",
        "`+0x1A0` remains uninitialized by retail code",
        "The alternate constructor at `0x005FC450` and its remaining family remain unreconstructed",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_sub_list_lifecycle_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "sub_list_lifecycle_005fd970_005fdbdf.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FD970",
        "0x005FD9AF",
        "0x005FD9B0",
        "0x005FD9CF",
        "0x005FD9D0",
        "0x005FD9FF",
        "0x005FDA00",
        "0x005FDA2F",
        "0x005FDA30",
        "0x005FDB8F",
        "0x005FDB90",
        "0x005FDBDF",
        "0x005FDBE0",
        "0x005FDE90",
        "0x005FDF10",
        "0x00649908",
        "0x006137BE",
        "624 bytes",
        "252",
        "8B121BD182EF365F60B4498F1026D4D610407D6055D35990010FEB346541721C",
        "A104544A3D4095697C3F662A764D4BCA92F37027",
        "SubList::func_0013B710",
        "SubList::func_0013B740",
        "func_0013B770",
        "func_0013B820",
        "slots 21 and 22",
        "stores `-1` at `+0x18` and `+0x1C`",
        "clears the byte at `+0x3D`",
        "tests only bit zero of its flags argument",
        "invokes that object's first vtable slot with flags value one",
        "clears `+0x34`",
        "first argument is presently unread",
        "returns one",
        "thirteen guarded reads",
        "-1` as an explicit null marker",
        "11.76f",
        "9.92f",
        "low word equal to `0xFFFF`",
        "Context at `+0x08`",
        "`0x004D13A0`",
        "`CallSubListItemDeletingDestroy`",
        "`CallSubListCreateSubList_005FDBE0`",
        "native-fixture calling adapter",
        "fatal error LNK1120: 4 unresolved externals",
        "fatal error LNK1120: 2 unresolved externals",
        "FAIL: SubList +0x18 has the setup-dependent expected value",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_sub_list_collection_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "sub_list_collection_005fdbe0_005fdddf.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FDBE0",
        "0x005FDC2D",
        "0x005FDC41",
        "0x005FDC4F",
        "0x005FDC50",
        "0x005FDC9A",
        "0x005FDC9F",
        "0x005FDCA0",
        "0x005FDDCA",
        "0x005FDDCF",
        "0x005FDDD0",
        "0x005FDDD4",
        "0x005FDDDF",
        "512 bytes",
        "212",
        "9FA3A3EEC77EB2A57096D2E4075364B080C65B513E3CC8285030735843906F75",
        "130CA86A06C565885C8C32A2809763EAC6F2C41B",
        "0x00649908",
        "requests twelve bytes",
        "does not read that argument",
        "0x006137B0",
        "0x006014B0",
        "0x0064A140",
        "clears the linked-list head at `+0x08`",
        "0x005FDC50",
        "0x004D1380",
        "leaves the corresponding identifier field unchanged",
        "0x00601580",
        "vtable method at `+0x10`",
        "0x005FDCA0",
        "0x00542AA0",
        "fourteen direct transfers",
        "`+0x30` reference",
        "`+0x38` reference",
        "immediate size two",
        "unconditional",
        "0x006015A0",
        "vtable method at `+0x14`",
        "fifteen transfer operations",
        "loads the word at `+0x04` into `AX`",
        "fatal error LNK1120: 4 unresolved externals",
        "recorded sequence showed both transfers with size four",
        "FAIL: 0x005FDCA0 emits the +0x38 reference identifier after collection serialization",
        "uses the retail immediate size two",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_sub_list_targets_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "sub_list_targets_005fddf0_005fdf8f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FDDF0",
        "0x005FDDF2",
        "0x005FDDFF",
        "0x005FDE00",
        "0x005FDE32",
        "0x005FDE3F",
        "0x005FDE40",
        "0x005FDE89",
        "0x005FDE8F",
        "0x005FDE90",
        "0x005FDEFF",
        "0x005FDF0F",
        "0x005FDF10",
        "0x005FDF7F",
        "0x005FDF8F",
        "0x00649908",
        "416 bytes",
        "204",
        "BCD3EEDF2E67DDDBCAC4E92C8EAFB1EAC328A7673704FDB40D88F4862209E5BF",
        "CBF9116E065CCB5B03246E9EE7E207A52765B97A",
        "always returns false",
        "removes eight stack bytes",
        "unsigned byte",
        "target `+0x48`",
        "below seven",
        "virtual slot at `+0x54`",
        "through virtual slot `+0x58`",
        "always returns true",
        "without testing `+0x34` for null",
        "byte `+0x0C` equals one",
        "no explicit collection length or cycle guard",
        "`SubList +0x08`",
        "Pointer at context `+0x0C`",
        "Pointer at that object `+0x8C`",
        "`0x00411460`",
        "virtual slot `+0xD0`",
        "virtual slot `+0xCC`",
        "Low word at `SubList +0x04`",
        "compares the stored target field with the proposed target again",
        "No synthetic null guard is added",
        "fatal error LNK1120: 5 unresolved externals",
        "FAIL: 0x005FDE90 attaches the new target with context, +0x04, and zero",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_sub_list_master_notification_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "sub_list_master_notification_005fdf90_005fe06f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FDF90",
        "0x005FE06F",
        "0x005FDFDB",
        "0x005FE04B",
        "0x005FE06A",
        "0x00649908",
        "224 bytes",
        "95",
        "F86C4A47F47C8638680C128492ECA580B3A7FF25AABD12344EFA57367E6F6F1E",
        "2F465FEE6891D8D32B1A8EF301A8309F160CC433",
        "SubList::func_0013C0D0",
        "world `+0xFC`",
        "sign-extends the 16-bit count at header `+0x08`",
        "current master's identifier is the 16-bit value at current `+0x06`",
        "record's 16-bit identifier at `+0x06`",
        "that final value remains in the register",
        "A non-zero held value invokes the player notification virtual slot",
        "A zero held value suppresses only the player notification",
        "The collection pointer remains unchecked on the matched-record path.",
        "fatal error LNK1120: 1 unresolved externals",
        "PASS: SubList master notification at 0x005FDF90 through 0x005FE06F",
        "No synthetic null guard is added for `+0x34`",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_sub_list_action_name_accessors_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "sub_list_action_name_accessors_005fe070_005fe1cf.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FE070",
        "0x005FE18F",
        "0x005FE190",
        "0x005FE1A0",
        "0x005FE1B0",
        "0x005FE1C0",
        "0x005FE1CF",
        "0x005FE145",
        "0x005FE148",
        "0x005FE0FB",
        "0x005FE124",
        "0x005FE11F",
        "352 bytes",
        "150",
        "99",
        "DA5D64AF42B4E554FF8066359CBA04375EDB3BEC4AD982C7742623DBFE9F17B3",
        "D50B12E726A09AD94C1915CB16FC4B854C97F791",
        "SubList::func_0013C260",
        "func_0013C430",
        "func_0013C440",
        "func_0013C450",
        "func_0013C460",
        '"MoveNoSearch"',
        '"Unknown"',
        "REPNE SCASB",
        "NOT ECX",
        "REP MOVSD",
        "REP MOVSB",
        "destination bytes after the terminator are left unchanged",
        "does not bound the copied length",
        "changes only the one byte at `+0x3C`",
        "fatal error LNK1120: 5 unresolved externals",
        "PASS: SubList action-name and field accessors at 0x005FE070 through 0x005FE1CF",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_sub_list_move_wait_selector_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "sub_list_move_wait_selector_005fe280.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FE280",
        "0x005FE2CF",
        "0x005FE2AF",
        "0x005FE2B9",
        "0x005FE2C3",
        "0x005FE2C6",
        "0x006499EC",
        "0x006499A08",
        "0x006499A48",
        "0x005FE2D0",
        "0x006355C8",
        "80 bytes",
        "35",
        "25",
        "10",
        "F304F9B05C30F81609ACB57C3E987A61AE9C5F99AC93BE3AECF6DDDB925989E6",
        "095A8E9C601984EE5E5A07E38E30C7844274B6F4",
        "MOV AL, BYTE PTR [ESP + 4]",
        "FCOMP DWORD PTR [0x006355C8]",
        "a field less than zero or an unordered field",
        "including negative zero",
        "NaN must select the common Wait path",
        '"Wait"',
        '"Move"',
        "stores the low byte of its stack argument at `+0x0C`",
        "The first build-script list omitted the new executable",
        "The new fixture initially omitted `pc_sub_list_test_virtuals.h`",
        "unresolved external symbol",
        "SubList::SelectMoveOrWait_005FE280(unsigned char)",
        "fatal error LNK1120: 1 unresolved externals",
        "std::isgreaterequal(m_field20_float, 0.0f)",
        "std::isgreaterequal(m_field24_float, 0.0f)",
        "100% tests passed, 0 tests failed out of 28",
        "Every case calls the action seam exactly once",
        "The original performs a virtual call through vtable slot `+0x5C`",
        "The original does not explicitly set a return value",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_sub_list_action_setter_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "sub_list_action_setter_005fe2d0.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FE2D0",
        "0x005FE47F",
        "0x005FE42F",
        "0x005FE454",
        "0x005FE476",
        "0x005FE479",
        "0x006499EC",
        "0x00649A48",
        "0x005FE280",
        "0x00627D36",
        "0x006015E0",
        "0x00601CF0",
        "0x005FE457",
        "0x005FE317",
        "0x007912A0",
        "0x424",
        "0x74",
        "0x0057EE00",
        "0x0057EE30",
        "0x6E",
        "0x0057B7E0",
        "0x38",
        "0x3C",
        "0x20",
        "0x24",
        "0x0C",
        "0x38 - 0x0C",
        "0x44",
        "0x006137B0",
        "0x30",
        "0x34",
        "0x18",
        "0x005FFCA0",
        "0x005FD9D0",
        "0x00649E90",
        "0x00601C20",
        "0x005FE1C0",
        "432 bytes",
        "148",
        "BFB32043161912E8D71D39C47F748A46B08558B28972A633E51FB4649F9A8FA6",
        "C10C0B22D4A02DF643D136E97E4357306BD8D3F2",
        "RET 4",
        "RET 0x18",
        "try level `-1`",
        "Action `2` selects the Wait path",
        "Action `4` selects the Search path",
        "Action `11` selects the Move path",
        '"Wait"',
        '"Search"',
        '"Move"',
        "The collection is cleared before the new action byte is stored",
        "world pointer at context `+0x08`, not the context pointer itself",
        "Raw dword at `+0x20`",
        "Raw dword at `+0x24`",
        "Constant `0.3f`",
        "Master `+0x34` or world `+0x18`",
        "calls its own vtable slot `+0x5C` recursively with action `2`",
        "clears the collection a second time",
        "error C2118: negative subscript",
        "error C2148: total size of array must not exceed 0x7fffffff bytes",
        "error C2607: static assertion failed",
        "0x38 - 0x0C",
        "error LNK2019: unresolved external symbol",
        "SubList::SetAction_005FE2D0(unsigned char)",
        "fatal error LNK1120: 1 unresolved externals",
        "100% tests passed, 0 tests failed out of 29",
        "corrected the `0x0057EE00` source from the context pointer to the world pointer",
        "renamed from `Prepend` to `Add`",
        "constructor-returns-null case",
        "Allocation requests exactly `0x44` bytes",
        "Collection add precedes the write of one to the new object's `+0x3C`",
        "clear the collection a second time",
        "invoke context slot `+0x40`",
        "Exception unwinding is not modeled",
        "Final linked-image placement and byte equivalence remain pending",
        "The next contiguous method begins at `0x005FE480`",
    ):
        assert token in normalized_analysis, token


def test_pc_sub_list_target_resolvers_constructors_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "sub_list_target_resolvers_constructors_005fe1d0_005fe27f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FE1D0",
        "0x005FE27F",
        "0x005FE1E9",
        "0x005FE1EC",
        "0x005FE209",
        "0x005FE20C",
        "0x005FE210",
        "0x005FE235",
        "0x005FE240",
        "0x005FE27A",
        "0x00411460",
        "0x005FD970",
        "0x005FD9D0",
        "0x006499EC",
        "func_0013C470",
        "func_0013C4B0",
        "176 bytes",
        "72",
        "3978D813E561277A8F758D38195E1A1BA80459A566D079A17F443383494AE3E5",
        "938F34F9523361A39635E869A42D3AEACB2669FD",
        "Identifier zero is valid",
        "distinct pointers for both arguments",
        "Arguments two through five remain raw 32-bit values",
        "fatal error LNK1120: 4 unresolved externals",
        "FAIL: 0x005FE1D0 resolves one positive identifier",
        "FAIL: 0x005FE240 passes its first argument and setup one to the player constructor",
        "PASS: SubList target resolvers and derived constructors at 0x005FE1D0 through 0x005FE27F",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_conai_object_helpers_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "conai_object_helpers_005fc0c0_005fd84f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FC0C0",
        "0x005FC110",
        "0x005FC160",
        "0x005FC190",
        "0x005FC1B0",
        "0x005FC210",
        "0x005FC250",
        "0x005FC270",
        "0x005FC2A0",
        "0x005FC2B0",
        "0x005FC2C0",
        "0x005FC2D0",
        "0x005FC2E0",
        "0x005FC300",
        "0x005FD640",
        "0x005FD6A0",
        "0x005FD6C0",
        "0x005FD730",
        "0x005FD7B0",
        "0x005FD7C0",
        "0x005FD7D0",
        "0x005FD7E0",
        "0x005FD7F0",
        "0x005FD800",
        "0x005FD810",
        "0x005FD820",
        "0x005FD830",
        "0x005FD840",
        "592 bytes",
        "299 x86 instructions",
        "08BED94AEB0D9C8CE82206E7F21C96517543F1B7126D507AA3F31D72415685F2",
        "528 bytes",
        "288 x86 instructions",
        "596078372C11DCA4D5AEE664F25E839A902DC1DE3E97EF402554695749A2D638",
        "The two ranges are separated by the reconstructed BuildAI constructor pair",
        "the `ConAIObject` sentinel's `+0x6C` link",
        "Pushes `1` as the one stack argument",
        "Calls the first vtable slot.",
        "newest-to-older direction, while `+0x6C` is the oldest-to-newest direction",
        "`+0x6C` is the oldest-to-newest direction",
        "A negative count still visits the same list as a positive count",
        "Only zero is treated as the empty-list special case",
        "Initialize three identifiers to `-1`",
        "clear six floats and `+0x68`",
        "install base vtable `0x00649804`",
        "terminate `+0x10`",
        "leaves 63 of the 64 text bytes unchanged",
        "receives ten arguments",
        "It uses bounded-text helper `0x00614D60` with count `0x3F`",
        "clears the integer field at `+0x68`",
        "copies and zero-pads 63 text bytes",
        "leaves the final text byte at `+0x4F` unchanged",
        "copies only the source text plus its terminating byte",
        "does not zero-pad the remaining text buffer",
        "install base vtable `0x00649804`",
        "first installs the derived vtable",
        "changes the final observed vtable to the base vtable",
        "do not reinitialize the base identifiers, floats, or text buffer",
        "Compare `+0x50` and `+0x54`",
        "returns true only when both compare equal",
        "clamping a negative result to zero",
        "parts of one reconstructed object family",
        "Cross-slice relationships",
        "flags value of one",
        "The list cleanup helpers trust the linked-list invariants"
    ):
        assert token in normalized_analysis, token


def test_pc_conai_component_serialize_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "conai_component_serialize_005fb450_005fb92f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FB450",
        "0x005FB92F",
        "0x005FB926",
        "0x005FB930",
        "0x00639EC0",
        "0x00649500",
        "0x00542AA0",
        "0x00553EA0",
        "0x00439380",
        "0x005812D0",
        "0x005FD4D0",
        "0x005629D0",
        "0x005FD7C0",
        "0x005FD7D0",
        "0x005FD7E0",
        "0x005FD7F0",
        "0x005FD800",
        "0x005FD810",
        "0x005FD820",
        "0x005FD830",
        "0x005FC2A0",
        "1,248 bytes",
        "428",
        "815559DFC6AC5962FEDE16232B7EBEF3C19364E2F30EB7081A019ED8C49FC9E2",
        "The next vtable slot in both tables is `0x005FB930`.",
        "`Serialize005FB450` is still an observational reconstruction name.",
        "Every outward data transfer calls `0x00542AA0`.",
        "The method emits eight fixed component transfers before walking either list.",
        "Signed first-list count at `ConAIComponent +0xF0`",
        "Length of text at `+0x1F8`, excluding its terminator",
        "Text bytes at `+0x1F8`, excluding its terminator",
        "The value at `+0x310` is not transferred by this method.",
        "component offset `+0x160`",
        "The loop does not read `+0xF0` to decide whether an item exists.",
        "a mismatched count does not truncate or extend the item walk",
        "Every visited list item contributes exactly fifteen transfers.",
        "Value at `+0x04`",
        "Getter `0x00553EA0`",
        "Value at `+0x74`",
        "Getter `0x005629D0`",
        "transfers exactly that many text bytes",
        "It does not transfer the NUL terminator.",
        "The second traversal has the same fifteen-transfer item order",
        "It does not treat a zero `+0x174` as an empty-list special case.",
        "8 + 45 + 1 + 30 = 84",
        "sets the first-list count to two while linking three items",
        "sets the second-list count to zero while linking two items",
        "twenty-five external getter calls",
        "Direct component field transfers use the original field addresses.",
        "Getter-result transfers are checked by value and order",
        "The required red state was reproduced before implementation.",
        "exactly one unresolved external",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_conai_plan_loader_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "conai_plan_loader_005fb930_005fbc0f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FB930",
        "0x005FBC0F",
        "0x005FBC03",
        "0x00639EC4",
        "0x00649504",
        "0x005FB450",
        "0x00553E90",
        "736 bytes",
        "236",
        "08785E7E6012D1E63BA9492EBDCA49B751938287912E66EF66F6B28E8DE7EAE4",
        "RET 0x18",
        "Ten NOP bytes",
        "func_0013EE20",
        "ConAI::LoadPlan",
        "six-stack-argument thiscall method",
        "returns `0` when the plan stream cannot be opened",
        "0x005FBC20",
        "0x005FC0C0",
        "0x005FC110",
        "0x00614D60",
        "0x3F",
        "0x0067069C",
        "NONE",
        "0x006812F8",
        "There is no construction plan to load.",
        "0x00681180",
        "NULL",
        "0x0068133C",
        "Loading construction plan in file '%s'.",
        "0x0061442B",
        "0x006139A1",
        "0x100-byte stack buffer",
        "0x006156B0",
        "0x0061567C",
        "0x00673FDC",
        " %c%c",
        "0x00681320",
        "%f %f %f %f %f %f %d %s ",
        "The first three parsed floats receive the component fields at",
        "`+0x2FC`, `+0x300`, and `+0x304` respectively.",
        "The fourth parsed float remains unchanged.",
        "0x005FBFD0",
        "transformed first and second floats",
        "0x006137B0",
        "0x005FC1B0",
        "Transformed parsed float three",
        "Raw parsed float four",
        "raw 32-bit `INC` wrap semantics",
        "0x00613896",
        "0x00614E60",
        "0x006146B8",
        ".tmp",
        "Malformed rows are not rejected",
        "Allocation failure is not guarded",
        "Exception unwind state",
        "fatal error LNK1120: 1 unresolved externals",
        "Seven scanner calls",
        "Four line reads plus one end-of-stream result",
        "Two `0x80`-byte allocations",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_conai_plan_helpers_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "conai_plan_helpers_005fbc10_005fbe0f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FBC10",
        "0x005FBC20",
        "0x005FBE0F",
        "0x005FBDFE",
        "0x0045A4C6",
        "0x0048B7A5",
        "0x005FB978",
        "0x006355D0",
        "0x006355C8",
        "0x00635978",
        "512 bytes",
        "156",
        "302A78D92E1E3C867114F045F076B10F65C0784EA83347D54888D6AC3CD51106",
        "Nine NOP bytes occupy",
        "`RET 0x14` therefore identifies a thiscall helper with five stack arguments.",
        "`GetText005FBC10` and `UpdateFirstList005FBC20` are observational",
        "All five values are stored before validation.",
        "The first two arguments are signed 32-bit integers.",
        "equality and unordered values take the rejection path",
        "visits every linked item",
        "The second list at `+0x178` and its count at `+0x174` remain untouched.",
        "component-offset `+0x160`.",
        "`+0xF0` does not bound the loop.",
        "`0x005FD840`, `0x005FD850`, and `0x005FD860`.",
        "Translated `+0x50` minus half of `+0x5C` is below zero.",
        "Translated `+0x54` plus half of `+0x60` exceeds the second signed integer minus one.",
        "Equality is retained.",
        "The signed count at `+0xF0` is decremented once with raw 32-bit `DEC`",
        "An `INT_MIN` count therefore wraps to `INT_MAX`.",
        "Traversal resumes at the removed item's former successor.",
        "It can become negative if it was already inconsistent with the linked ring,",
        "and an `INT_MIN` count wraps to `INT_MAX` after one removal.",
        "wraps that count to `INT_MAX`",
        "links eight items while storing a deliberate count of nine",
        "Exact lower-X equality.",
        "Exact upper-Y equality.",
        "producing twenty-four setter calls for eight items",
        "The count changes from nine to six, proving it is not a loop bound.",
        "leaves the second list unchanged.",
        "exactly two unresolved external methods",
        "func_0013EEF0",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_conai_query_methods_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "conai_query_methods_005fbe10_005fbf6f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FBE10",
        "0x005FBE60",
        "0x005FBEE0",
        "0x005FBF6F",
        "0x005FC270",
        "0x005FC2B0",
        "0x005FC2C0",
        "0x005FC2E0",
        "0x005FD7D0",
        "0x005FD7E0",
        "0x005812D0",
        "0x005CA680",
        "0x00639ECC",
        "0x0064950C",
        "0x00639ED0",
        "0x00649510",
        "0x00639ED4",
        "0x00649514",
        "352 bytes",
        "158",
        "071521642FE8F617121EE80FCC8A7AE20D5AC3792A1309A6B73C4700EACC439F",
        "The vtable order is `0x005FBE10`, `0x005FBEE0`, and `0x005FBE60`.",
        "all method names here are observational reconstruction names",
        "component offset `+0x160`",
        "The signed count at `+0xF0` is neither read nor changed.",
        "compares `+0x50` and `+0x54`",
        "stores its second argument in the matched item's `+0x78` field",
        "Later duplicate matches are not visited.",
        "Clears `+0x74` through `0x005FC2B0`.",
        "Clears `+0x78` through `0x005FC2C0`.",
        "Reads `+0x0C` through external getter `0x005812D0`.",
        "Passes `-1` to external method `0x005CA680`.",
        "Decrements `+0x7C` through `0x005FC2E0` only when its second argument is one.",
        "Returns the value read from `+0x0C`.",
        "The getter call happens before the method call.",
        "obtained through getters `0x005FD7D0` and `0x005FD7E0`",
        "links three first-list items while deliberately storing a count of zero",
        "proving that all three methods stop at the first match",
        "`0x005FBE10` updates only the first duplicate match's `+0x78`.",
        "`0x005CA680` receives `-1`.",
        "Missed query and position searches return `0xFFFFFFFF`",
        "exactly three unresolved external methods",
        "func_0013F190",
        "func_0013F220",
        "func_0013F2F0",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_conai_position_lookup_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "conai_position_lookups_005fbf70_005fc0bf.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "0x005FBF70",
        "0x005FBFA0",
        "0x005FBFD0",
        "0x005FC070",
        "0x005FC0BF",
        "0x00639ED8",
        "0x00649518",
        "0x00639EDC",
        "0x0064951C",
        "0x00493975",
        "0x004A69AE",
        "0x004A7599",
        "0x005FBAF0",
        "0x005FBF7C",
        "0x005FBFAC",
        "336 bytes",
        "145",
        "4DB0CFC1BF3E39A38611C214E56F11F739271AAFE1C7737423E36F93597F2EA6",
        "The second two callables are absent from those vtable slots.",
        "All method names here are observational reconstruction names.",
        "The third argument is a signed 32-bit repeat count.",
        "tested for null before the repeat count is read.",
        "A missing position therefore returns safely even when the repeat count is positive.",
        "a positive count invokes one accessor once per repetition.",
        "The decrement helper clamps a negative result to zero after each call.",
        "component offset `+0x160`",
        "inline sentinel at `+0xF4`",
        "component offset `+0x1E4`",
        "inline sentinel at `+0x178`",
        "A partial coordinate match is therefore a miss and advances to the next item.",
        "returns the first-list duplicate before consulting the second list.",
        "Positive-count wrappers miss safely when both lists contain no match.",
        "exercising the retail clamp in `0x005FC2E0`.",
        "caused a positive-count partial-coordinate miss to dereference a null item.",
        "exactly four unresolved external methods",
        "fatal error LNK1120: 4 unresolved externals",
        "Final linked-image placement and byte equivalence remain pending.",
    ):
        assert token in normalized_analysis, token


def test_pc_resource_ai_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "resource_ai_component_0048a030_0048a11f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "240 bytes, 81 instructions",
        "55BD28E8FD2BD76878E3E42531437F0A07557BE231BDA0374A043C86ADF710B0",
        "0x0048A030",
        "0x0048A070",
        "0x0048A090",
        "0x0048A110",
        "0x0063996C",
        "0x0048A30E",
        "0x0048A6AE",
        "0x0048A9E1",
        "RET 0x18 establishes six four-byte stack arguments",
        "The direct call site at `0x0048A30E` pushes exactly six stack words",
        "Store zero at `+0xF0` and its second argument at `+0xF4`",
        "requests a four-byte guarded read from the stream identified by its second stack argument into `+0xF4`",
        "void ReadGuardedBytes_00542850(std::uint32_t streamDescriptor, void *destination, std::uint32_t count)",
        "The larger retail Resource AI-derived object beginning at `+0xF8` is not modeled",
    ):
        assert token in normalized_analysis, token


def test_pc_inf_ai_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "inf_ai_component_5f6fa0_5f6fff.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "96 bytes, 40 instructions",
        "B738A3EA7CA058A4CD7B8564360D4D5AF59530327CC88F1930028A359FB003BF",
        "0x005F6FA0",
        "0x005F6FD0",
        "0x005F6FF0",
        "0x00649100",
        "0x0048F31C",
        "0x0048FA00",
        "vtable `0x0064907C` and tail-transfers to `0x005C31C0`",
        "Therefore, this method's first argument becomes the InfAI component's owner identifier",
        "The larger retail InfAI-derived object beginning at `+0xF0` is not modeled",
    ):
        assert token in normalized_analysis, token


def test_pc_trade_ai_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "trade_ai_component_5f5b90_5f5c3f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "176 bytes, 68 instructions",
        "DF472EDA1E71E4FF9D08E9D0B9C4098ABB053237106C0E662D104877F6A4CD0C",
        "0x005F5B90",
        "0x005F5BD0",
        "0x005F5BF0",
        "0x005F5C20",
        "0x00648924",
        "0x0048A344",
        "0x0048A6E4",
        "Trade AI component size of `0xF4` bytes",
        "The meaning of `+0xF0` remains unknown; it is only observed to be cleared",
        "The larger retail Trade AI-derived object beginning at `+0xF4` is not modeled",
    ):
        assert token in normalized_analysis, token


def test_pc_tactical_ai_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "tactical_ai_component_5f5d90_5f5def.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "144 bytes, 60 instructions",
        "28CE48602C23CCD58CDE565B7D83F96765088224267ADC44FCED2F78815A05D4",
        "0x005F5D90",
        "0x005F5DC0",
        "0x005F5DE0",
        "0x00648AE4",
        "0x0047F69C",
        "0x0047FAB0",
        "Therefore, this method's first argument becomes the Tactical AI component's owner identifier",
        "temporary Tactical AI vtable `0x00648AE4`",
        "The larger retail Tactical AI-derived object beginning at `+0xF0` is not modeled",
    ):
        assert token in normalized_analysis, token


def test_pc_strategy_ai_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "strategy_ai_component_5f5df0_5f5e4f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "96 bytes, 40 instructions",
        "1C72709E5EE9DABF21BFC2FBE25F7A41C6389145ECCB14746BB7EC3D95DD1FAC",
        "0x005F5DF0",
        "0x005F5E20",
        "0x005F5E40",
        "0x00648BA0",
        "0x00488487",
        "0x0048861A",
        "Therefore, this method's first argument becomes the Strategy AI component's owner identifier",
        "temporary Strategy AI vtable `0x00648BA0`",
        "The larger retail Strategy AI-derived object beginning at `+0xF0` is not modeled",
    ):
        assert token in normalized_analysis, token


def test_pc_ai_object_construction_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "ai_object_construction_5f6100_5f624f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "96 bytes, 43 instructions",
        "B889DEA88BE1DAE0335B8727A7CE668736C05A496D51A37350B53972BA1AD8A1",
        "160 bytes, 58 instructions",
        "3843DFC5A3D49EC8E96149405F8A9267D75292C90630F7D26B789CE29C0CE104",
        "seventeen direct relative calls",
        "0x3E8",
        "0x3F2",
        "module-type value",
        "unusedArgument010",
        "outer base-object extent of `0xF0` bytes",
        "The meanings of `+0x90`, `+0x94`, `+0x98`, `+0xA0`, `+0xA4`, `+0xE4`, `+0xE8`, and `+0xEC` remain unknown",
    ):
        assert token in normalized_analysis, token


def test_pc_ai_object_lifecycle_analysis_documents_evidence() -> None:
    analysis = (
        (PROJECT_ROOT / "analysis" / "ai_object_lifecycle_5f6160_5f624f.md")
        .read_text(encoding="utf-8")
    )

    normalized_analysis = " ".join(analysis.split())

    for token in (
        "240 bytes, 95 instructions",
        "1B04EEC6F2EBF09E10385305354FE62F660CDE292146183581DC8A061AE6B169",
        "0x005F6160",
        "0x005F6180",
        "0x005F6190",
        "0x005F6250",
        "0x00648EE0",
        "0x00648EE4",
        "closes the shared stream before freeing the outer object",
        "The meanings of `+0x98`, `+0xA0`, and `+0xA4` remain unknown",
    ):
        assert token in normalized_analysis, token


def test_pc_native_render_and_memory_translations_exist() -> None:
    render_root = PROJECT_ROOT / "src" / "pc" / "render"
    memory_root = PROJECT_ROOT / "src" / "pc" / "memory"
    core_root = PROJECT_ROOT / "src" / "pc" / "core"
    ui_root = PROJECT_ROOT / "src" / "pc" / "ui"
    performance_root = PROJECT_ROOT / "src" / "pc" / "performance"
    ai_root = PROJECT_ROOT / "src" / "pc" / "ai"
    expected_ai_sources = {
        "conai_component_005fada0_005fb44f.cpp": (
            "0x005FADA0",
            "0x005FB44F",
            "0x005FAE8F",
            "0x005FAEBB",
            "0x005FB3C0",
            "0x005FB44F",
            "0x005FC160",
            "0x005FC0C0",
            "0x005FC110",
            "0x005F6250",
            "0x006494C4",
            "0x004A60BF",
            "0x004A610F",
            "0x005FAEA3",
            "0x004AA11",
            "kConAIModuleTypeId = 0x3EA",
            '"ConAI"',
            "ownerId, std::uint32_t argument008",
            "Construct005FAEC0(std::uint32_t ownerId, std::uint32_t streamDescriptor)",
            "ConstructConAIObject_005FC160(&fieldF4)",
            "ConstructConAIObject_005FC160(&field178)",
            "fieldF4.field6C = &fieldF4",
            "fieldF4.field70 = &fieldF4",
            "field178.field6C = &field178",
            "field178.field70 = &field178",
            "field2FC = -1.0f",
            "field300 = -1.0f",
            "field304 = -1.0f",
            "field308 = kConAIDestroyedListMarker",
            "field30C = kConAIDestroyedListMarker",
            "field310 = 0",
            "field1F8[0] = '\\0'",
            "if (fieldF0 > 0)",
            "DestroyFirstConAIList_005FC0C0(this)",
            "DestroySecondConAIList_005FC110(this)",
            "The machine code contains 39 guarded-read call sites: eight fixed",
            "0x005FC1B0",
            "0x005FC2B0",
            "0x005FC2C0",
            "0x005FC300",
            "0x004392D0",
            "0x005CA680",
            "0x005FD870",
            "0x006137B0",
            "ReadGuardedBytes_00542850(streamDescriptor, &fieldF0, sizeof(fieldF0))",
            "ReadGuardedBytes_00542850(streamDescriptor, &textLength, sizeof(textLength))",
            "ReadGuardedBytes_00542850(streamDescriptor, field1F8, textLength)",
            "ReadGuardedBytes_00542850(streamDescriptor, &field30C, sizeof(field30C))",
            "ReadGuardedBytes_00542850(streamDescriptor, &local13c, sizeof(local13c))",
            "The alternate constructor does not bound either serialized text length.",
            "cleanup traversal starts at the sentinel's oldest link at +0x6C",
            "Byte-equivalence verification is still pending.",
        ),
        "conai_component_serialize_005fb450_005fb92f.cpp": (
            "0x005FB450",
            "0x005FB92F",
            "0x005FB926",
            "0x005FB930",
            "0x00542AA0",
            "0x00553EA0",
            "0x00439380",
            "0x005812D0",
            "0x005FD4D0",
            "0x005629D0",
            "0x005FD7D0",
            "0x005FD7E0",
            "0x005FD7F0",
            "0x005FD800",
            "0x005FD810",
            "0x005FD820",
            "0x005FD830",
            "0x005FC2A0",
            "kSerializationTransferSize = 4",
            "kTextBufferSize = 0x104",
            "TransferValue(serializer, &fieldF0);",
            "TransferValue(serializer, &field174);",
            "CallConAIObjectGetter00553EA0(item)",
            "CallConAIObjectGetter00439380(item)",
            "CallConAIObjectGetter005812D0(item)",
            "CallConAIObjectGetter005FD4D0(item)",
            "CallConAIObjectGetter005629D0(item)",
            "item != &fieldF4 && item != nullptr",
            "item != &field178 && item != nullptr",
            "Neither count controls its corresponding loop.",
            "does not add a new bound",
            "Byte-equivalence verification is still pending.",
        ),
        "conai_plan_loader_005fb930_005fbc0f.cpp": (
            "0x005FB930",
            "0x005FBC0F",
            "0x005FBC20",
            "0x005FC0C0",
            "0x005FC110",
            "0x005FBFD0",
            "0x005FC1B0",
            "0x005F63A0",
            "0x00614D60",
            "0x0061442B",
            "0x006139A1",
            "0x006156B0",
            "0x0061567C",
            "0x00613896",
            "0x00614E60",
            "0x006146B8",
            "0x006137B0",
            "0x0067069C",
            "0x00681180",
            "0x006812F8",
            "0x0068133C",
            "0x0066B374",
            "0x0066B0F4",
            "0x00673FDC",
            "0x00681320",
            "0x00673FD4",
            "LoadPlan005FB930",
            "kPlanNameCopyLength = 0x3F",
            "kLineBufferSize = 0x100",
            "kRowNameBufferSize = 0x40",
            "kConAIObjectSize = 0x80",
            "There is no construction plan to load.",
            "Loading construction plan in file '%s'.",
            "%f %f %f %f %f %f %d %s ",
            " %c%c",
            ".tmp",
            "field58 += field304;",
            "FindPositionFirstOrSecondList_005FBFD0(field50, field54)",
            "item->Construct005FC1B0(field50, field54, field58, field5C, field60, field64, field04, field10);",
            "IncrementFirstListCount(fieldF0);",
            "No malformed",
            "no allocation failure is guarded",
            "Exception unwind state",
            "Byte-equivalence verification is still pending.",
        ),
        "conai_plan_helpers_005fbc10_005fbe0f.cpp": (
            "0x005FBC10",
            "0x005FBC20",
            "0x005FBE0F",
            "0x005FBDFE",
            "0x0045A4C6",
            "0x0048B7A5",
            "0x005FB978",
            "0x006355D0",
            "0x006355C8",
            "0x00635978",
            "kHalf = 0.5;",
            "kZero = 0.0;",
            "kDeletingFlagBit = 1U",
            "ConAIVirtualDestroy",
            "IsBelowLowerBound",
            "ExceedsUpperBound",
            "TranslateItem",
            "ShouldRemoveItem",
            "static_cast<double>",
            "CallConAIObjectSetter005FD840",
            "CallConAIObjectSetter005FD850",
            "CallConAIObjectSetter005FD860",
            "GetField50_005FD7D0",
            "GetField54_005FD7E0",
            "GetField58_005FD7F0",
            "void DecrementCount(std::int32_t &count)",
            "DecrementCount(fieldF0);",
            "previous->field6C = next;",
            "next->field70 = previous;",
            "InvokeFirstVirtualDestroy(item, kDeletingFlagBit);",
            "item = next;",
            "does not add cycle protection",
            "Byte-equivalence verification is still pending.",
        ),
        "conai_query_methods_005fbe10_005fbf6f.cpp": (
            "0x005FBE10",
            "0x005FBE60",
            "0x005FBEE0",
            "0x005FBF6F",
            "0x005FC270",
            "0x005FC2B0",
            "0x005FC2C0",
            "0x005FC2E0",
            "0x005FD7D0",
            "0x005FD7E0",
            "0x005812D0",
            "0x005CA680",
            "kNoMatch = 0xFFFFFFFFu",
            "kMethodArgument = 0xFFFFFFFFu",
            "kDecrementFlag = 1U",
            "kClearField = 0",
            "NextFirstListItem",
            "FinishMatch",
            "MatchQuerySetField78_005FBE10",
            "MatchQueryGetField0C_005FBE60",
            "MatchPositionGetField0C_005FBEE0",
            "ConAIObject::AreFieldsEqual005FC270(*item, *query)",
            "item->SetField78_005FC2C0(value)",
            "CallConAIObjectGetter005812D0(item)",
            "CallConAIObjectMethod_005CA680(item, kMethodArgument)",
            "item->DecrementField7C_005FC2E0()",
            "item->GetField50_005FD7D0() == x",
            "item->GetField54_005FD7E0() == y",
            "does not detect cycles",
            "Byte-equivalence verification is still pending.",
        ),
        "conai_position_lookups_005fbf70_005fc0bf.cpp": (
            "0x005FBF70",
            "0x005FBFA0",
            "0x005FBFD0",
            "0x005FC070",
            "0x005FC0BF",
            "0x005FC2D0",
            "0x005FC2E0",
            "0x005FD7D0",
            "0x005FD7E0",
            "MatchPositionIncrementField7C_005FBF70",
            "MatchPositionDecrementField7C_005FBFA0",
            "FindPositionFirstOrSecondList_005FBFD0",
            "FindPositionSecondList_005FC070",
            "item != nullptr",
            "remaining > 0",
            "item->IncrementField7C_005FC2D0()",
            "item->DecrementField7C_005FC2E0()",
            "item->GetField50_005FD7D0() == x",
            "item->GetField54_005FD7E0() == y",
            "or detects cycles",
            "Byte-equivalence verification is still pending.",
        ),
        "build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.cpp": (
            "0x005FC310",
            "0x005FC44F",
            "0x005FD350",
            "0x005FD3BF",
            "0x004A6C40",
            "0x005FC358",
            "0x005FC4C1",
            "0x005FD640",
            "0x005F61B0",
            "0x006496A4",
            "0x00649780",
            "kBuildAIModuleTypeId = 0x3E9",
            '"Build AI"',
            "BuildAIListComponent *BuildAIListComponent::Construct005FD350()",
            "BuildAIComponent *BuildAIComponent::Construct005FC310(std::uint32_t ownerId, std::uint32_t argument008)",
            "fieldF0.Construct005FD350();",
            "field1A4 = 0;",
            "kEmptyText",
            "kNoneText",
            "CopyCString(field1A8[0], kEmptyText);",
            "for (std::size_t index = 1; index < 4; ++index) {",
            "CopyCString(field1A8[index], kNoneText);",
            "+0x1A0 word is not initialized",
            "Byte-equivalence verification is still pending.",
        ),
        "conai_object_helpers_005fc0c0_005fc30f_005fd640_005fd84f.cpp": (
            "0x005FC0C0",
            "0x005FC30F",
            "0x005FD640",
            "0x005FD84F",
            "0x005FC160",
            "0x005FC190",
            "0x005FC1B0",
            "0x005FC210",
            "0x005FC250",
            "0x005FC270",
            "0x005FC2A0",
            "0x005FC2B0",
            "0x005FC2C0",
            "0x005FC2D0",
            "0x005FC2E0",
            "0x005FC300",
            "0x005FD640",
            "0x005FD6A0",
            "0x005FD6C0",
            "0x005FD730",
            "0x005FD7B0",
            "0x005FD7C0",
            "0x005FD7D0",
            "0x005FD7E0",
            "0x005FD7F0",
            "0x005FD800",
            "0x005FD810",
            "0x005FD820",
            "0x005FD830",
            "0x005FD840",
            "kConAIBaseObjectVtable",
            "kConAIDerivedObjectVtable",
            "kConAIIdentifierDefaultValue",
            "kConAITextCopyLength",
            "kConAIDeletingFlagBit",
            "DestroyConAIList(ConAIObject &sentinel, std::int32_t *count)",
            "ConAIObject::Construct005FD640",
            "ConAIObject::DeletingDestroy005FD6A0",
            "ConAIObject::Construct005FD6C0",
            "ConAIObject::ConstructCopy005FD730",
            "ConAIObject::ScalarDestroy005FD7B0",
            "ConAIObject::Construct005FC160",
            "ConAIObject::DeletingDestroy005FC190",
            "ConAIObject::Construct005FC1B0",
            "ConAIObject::ConstructCopy005FC210",
            "ConAIObject::ScalarDestroy005FC250",
            "ConAIObject::AreFieldsEqual005FC270",
            "ConAIObject::GetField7C_005FC2A0",
            "ConAIObject::SetField74_005FC2B0",
            "ConAIObject::SetField78_005FC2C0",
            "ConAIObject::IncrementField7C_005FC2D0",
            "ConAIObject::DecrementField7C_005FC2E0",
            "ConAIObject::SetField7C_005FC300",
            "ConAIComponent::DestroyFirstList005FC0C0",
            "ConAIComponent::DestroySecondList005FC110",
            "CopyBoundedText_00614D60(field10, text, kConAITextCopyLength)",
            "FreeMemory_006137BE(this)",
            "Byte-equivalence verification is still pending.",
        ),
        "diplomacy_ai_component_005fa470_005fa5df.cpp": (
            "0x005FA470",
            "0x005FA5DF",
            "0x005FA4CE",
            "0x005FA4FB",
            "0x005FA5AE",
            "0x005FA5D0",
            "0x005F61B0",
            "0x005F6250",
            "0x00542850",
            "0x00649404",
            "0x006137BE",
            "0x0048A2C8",
            "0x0048A678",
            "0x005FA4E3",
            "0x0048AA11",
            "kDiplomacyAIModuleTypeId = 0x3EB",
            '"Diplomacy AI"',
            "ownerId, std::uint32_t argument008",
            "ownerId, std::uint32_t streamDescriptor",
            "kDiplomacyAIDefaultField = 0x31",
            "ReadGuardedBytes_00542850(streamDescriptor, &fieldF4[index], sizeof(fieldF4[index]))",
            "ReadGuardedBytes_00542850(streamDescriptor, &field11C[index], sizeof(field11C[index]))",
            "ReadGuardedBytes_00542850(streamDescriptor, &field144[index], sizeof(field144[index]))",
            "AIObjectIdentity::ScalarDestroy005F6250()",
            "Any larger retail Diplomacy AI-derived",
            "fields are not modeled and may begin at or after",
            "Byte-equivalence verification is still pending.",
        ),
        "emotional_ai_component_005f9fb0_005fa29f.cpp": (
            "0x005F9FB0",
            "0x005FA29F",
            "0x005FA0E7",
            "0x005FA10B",
            "0x005FA27C",
            "0x005FA290",
            "0x005F61B0",
            "0x005F6250",
            "0x00542850",
            "0x00649344",
            "0x006137BE",
            "0x0048A2DA",
            "0x0048A68A",
            "0x005FA0F3",
            "0x0048AA01",
            "kEmotionalAIModuleTypeId = 0x3EC",
            '"Emotional AI"',
            '"Aggressive"',
            '"Compassionate"',
            '"Defensive"',
            '"Friendly"',
            '"Passive"',
            '"Vengeful"',
            "ownerId, std::uint32_t argument008",
            "ownerId, std::uint32_t fieldF4StreamDescriptor",
            "kEmotionalAIDefaultFieldF4 = 0x31",
            "ReadGuardedBytes_00542850(fieldF4StreamDescriptor, &field, sizeof(field))",
            "CopyCString(field10C[index], kEmotionalAIStanceNames[index])",
            "AIObjectIdentity::ScalarDestroy005F6250()",
            "Any larger retail Emotional AI-derived",
            "fields are not modeled and may begin at or after",
            "Byte-equivalence verification is still pending.",
        ),
        "resource_ai_component_0048a030_0048a11f.cpp": (
            "0x0048A030",
            "0x0048A11F",
            "0x0048A06B",
            "0x0048A08B",
            "0x0048A102",
            "0x0048A116",
            "0x005F61B0",
            "0x005F6250",
            "0x00542850",
            "0x0063996C",
            "0x006137BE",
            "0x0048A30E",
            "0x0048A6AE",
            "0x0048A9E1",
            "kResourceAIModuleTypeId = 0x3EF",
            '"Resource AI"',
            '"ResAI"',
            "ownerId, std::uint32_t fieldF4Value,",
            "std::uint32_t unreadArgument010, std::uint32_t unreadArgument014,",
            "AIObjectIdentity::Construct005F61B0(kResourceAIName, kResourceAIModuleTypeId, ownerId, fieldF4Value)",
            "(deletingFlags & 1U)",
            "fieldF0 = nullptr",
            "fieldF4 = fieldF4Value",
            "ReadGuardedBytes_00542850(fieldF4StreamDescriptor, &fieldF4, sizeof(fieldF4))",
            "AIObjectIdentity::ScalarDestroy005F6250()",
            "Larger retail Resource AI-derived fields are not modeled and may begin at or after",
            "Byte-equivalence verification is still pending.",
        ),
        "inf_ai_component_5f6fa0_5f6fff.cpp": (
            "0x005F6FA0",
            "0x005F6FFF",
            "0x005F6FCA",
            "0x005F6FCF",
            "0x005F6FD0",
            "0x005F6FEB",
            "0x005F6FEE",
            "0x005F6FEF",
            "0x005F6FF0",
            "0x005F6FF6",
            "0x005F6FFB",
            "0x005F6FFF",
            "0x005F61B0",
            "0x005F6250",
            "0x00649100",
            "0x006137BE",
            "0x0048F31C",
            "0x0048FA00",
            "kInfAIModuleTypeId = 0x3ED",
            '"InfAI"',
            "ownerId, argument008",
            "(deletingFlags & 1U)",
            "AIObjectIdentity::ScalarDestroy005F6250()",
            "larger retail derived layout beginning at +0xF0 remains pending",
            "Byte-equivalence verification is still pending.",
        ),
        "trade_ai_component_5f5b90_5f5c3f.cpp": (
            "0x005F5B90",
            "0x005F5C3F",
            "0x005F5BC4",
            "0x005F5BCF",
            "0x005F5BD0",
            "0x005F5BEB",
            "0x005F5BEE",
            "0x005F5BEF",
            "0x005F5BF0",
            "0x005F5C1F",
            "0x005F5C20",
            "0x005F5C30",
            "0x005F5C35",
            "0x005F5C3F",
            "0x005F61B0",
            "0x005F6250",
            "0x00648924",
            "0x006137BE",
            "0x0048A344",
            "0x0048A6E4",
            "kTradeAIModuleTypeId = 0x3F2",
            '"Trade AI"',
            "ownerId, argument008",
            "ownerId, std::uint32_t unusedArgument008",
            "(deletingFlags & 1U)",
            "fieldF0 = 0",
            "AIObjectIdentity::ScalarDestroy005F6250()",
            "larger retail derived layout beginning at\n// +0xF4 remains pending",
            "Byte-equivalence verification is still pending.",
        ),
        "tactical_ai_component_5f5d90_5f5def.cpp": (
            "0x005F5D90",
            "0x005F5DEF",
            "0x005F5DBA",
            "0x005F5DBF",
            "0x005F5DC0",
            "0x005F5DDB",
            "0x005F5DDE",
            "0x005F5DDF",
            "0x005F5DE0",
            "0x005F5DE6",
            "0x005F5DEB",
            "0x005F5DEF",
            "0x005F61B0",
            "0x005F6250",
            "0x00648AE4",
            "0x006137BE",
            "0x0047F69C",
            "0x0047FAB0",
            "kTacticalAIModuleTypeId = 0x3F1",
            '"TacAI"',
            "ownerId, argument008",
            "(deletingFlags & 1U)",
            "AIObjectIdentity::ScalarDestroy005F6250()",
            "larger retail derived layout beginning at +0xF0 remains pending",
            "Byte-equivalence verification is still pending.",
        ),
        "strategy_ai_component_5f5df0_5f5e4f.cpp": (
            "0x005F5DF0",
            "0x005F5E4F",
            "0x005F5E1A",
            "0x005F5E1F",
            "0x005F5E20",
            "0x005F5E3B",
            "0x005F5E3E",
            "0x005F5E3F",
            "0x005F5E40",
            "0x005F5E46",
            "0x005F5E4B",
            "0x005F5E4F",
            "0x005F61B0",
            "0x005F6250",
            "0x00648BA0",
            "0x006137BE",
            "0x00488487",
            "0x0048861A",
            "kStrategyAIModuleTypeId = 0x3F0",
            '"Strategy AI"',
            "ownerId, argument008",
            "(deletingFlags & 1U)",
            "AIObjectIdentity::ScalarDestroy005F6250()",
            "larger retail derived layout beginning at +0xF0 remains pending",
            "Byte-equivalence verification is still pending.",
        ),
        "ai_object_construction_5f6100_5f6240.cpp": (
            "0x005F6100",
            "0x005F615F",
            "0x005F61B0",
            "0x005F6240",
            "0x005F615C",
            "0x005F6243",
            "0x005F624F",
            "0x00614D60",
            "0x00683CE8",
            "0x00674424",
            "0x3E8",
            "0x3F2",
            "kNameCopyLength = 0x3F",
            "moduleTypeId",
            "unusedArgument010",
            "field90 = kField90",
            "field94 = kField94",
            "field98 = kField98",
            "fieldE4 = kFieldE4",
            "fieldE8 = kFieldE8",
            "fieldEC = kFieldEC",
            "Byte-equivalence verification is still pending.",
        ),
        "ai_object_lifecycle_5f6160_5f6250.cpp": (
            "0x005F6160",
            "0x005F617B",
            "0x005F617E",
            "0x005F617F",
            "0x005F6180",
            "0x005F6186",
            "0x005F6187",
            "0x005F618F",
            "0x005F6190",
            "0x005F61AB",
            "0x005F61AE",
            "0x005F61AF",
            "0x005F6250",
            "0x005F6292",
            "0x005F6243",
            "0x005F624F",
            "0x00648EE0",
            "0x00648EE4",
            "0x006137BE",
            "0x00613896",
            "0x00792A3C",
            "(deletingFlags & 1U)",
            "historyLoggingEnabled != 0",
            "CommonAIHistoryStream_00792A3C != nullptr",
            "fieldA0 = 0",
            "baseObject.ScalarDestroy005F6180()",
            "Byte-equivalence verification is still pending.",
        ),
        "ai_object_identity_5f62a0_5f6300.cpp": (
            "0x005F62A0",
            "0x005F62A3",
            "0x005F62B0",
            "0x005F62FC",
            "0x005F6300",
            "0x005F6306",
            "0x005F62A4",
            "0x005F62AF",
            "0x005F62FD",
            "0x005F62FF",
            "0x005F6307",
            "0x005F630F",
            "0x00614D60",
            "0x00674424",
            "0x4C",
            "0x50",
            "0x98",
            "0x9C",
            "0x3F",
            "Unknown",
            "kOwnerNameCopyLength = 0x3F",
            "GetField98_005F6300",
            "Byte-equivalence verification is still pending.",
        ),
        "common_ai_history_logging_5f6310_5f6448.cpp": (
            "0x005F6310",
            "0x005F6390",
            "0x005F6391",
            "0x005F639F",
            "0x005F63A0",
            "0x005F6448",
            "0x00792A3C",
            "0x00680A3C",
            "0x006139A1",
            "0x00613896",
            "0x00614159",
            "0x00613FF9",
            "0x0061480B",
            "0x006154AC",
            "0x006144AF",
            "0x00617115",
            "kHistoryMessageBufferSize = 0x400",
            '"c:\\\\aoeai.txt"',
            '"wa"',
            '"Common AI History File Started %s"',
            '"P#%d\\n"',
            '"P#%d %s: %s\\n"',
            "filteredOwnerId != kAllOwners",
            "static_cast<std::uint32_t>(filteredOwnerId) != identity->ownerId",
            "AppendHistoryRecord005F63A0",
            "Byte-equivalence verification is still pending.",
        ),
    }

    expected_sources = {
        "blend_tables_419400.cpp": (
            "0x00419400",
            "0x004195D0",
            "0x006137B0",
            "0x400",
            "0xBE8",
            "0xBEC",
            "0x13",
            "0x12",
            "0x10",
            "0x11",
            "0xff",
        ),
        "edge_data_loader_418bd0.cpp": (
            "0x00418BD0",
            "0x00418F26",
            "0x00418F30",
            "0x00542B70",
            "0x00542CE0",
            "0x00542D10",
            "0x00542DD0",
            "0x00542EA0",
            "0x006137B0",
            "0x006137BE",
            "AllocateMemory_006137B0",
            "FreeMemory_006137BE",
            "0x110",
            "0x198",
            "0x19C",
            "0x1B4",
            "0x100",
            "0xFF",
            "47",
            "17",
            "kTilePairCount",
            "kBlockEntryCount",
            "tileEdgeData",
            "blockEdgeData",
            "edgeTransitionTable",
            '"DATA\\\\TILEEDGE.DAT"',
            '"DATA\\\\BLKEDGE.DAT"',
        ),
        "render_manager_deleting_destroy_4187f0.cpp": (
            "0x004187F0",
            "0x0041880B",
            "0x0041880D",
            "0x0041880E",
            "0x00418810",
            "0x006137BE",
            "Destroy()",
            "(flags & 1u) != 0",
            "return this;",
            "ret instruction at 0x0041880B",
            "Byte-equivalence verification is still pending.",
        ),
        "render_manager_scalar_destroy_418810.cpp": (
            "0x00418810",
            "0x00418A06",
            "0x00418A10",
            "0x00418BA0",
            "0x00635f84",
            "0x0041A440",
            "0x00635034",
            "0x00683CC0",
            "0x00683C80",
            "0x004D70F0",
            "0x00560F60",
            "0x00418A07",
            "0x00418A0F",
            "0x00418B92",
            "0x00418B9F",
            "waterAnimationSlp->Destroy()",
            "ownedObject018c->Destroy()",
            "ownedObject0190->Destroy()",
            "ownedObject0194->Destroy()",
            "SharedBaseObject::Destroy();\n    SharedBaseObject::Destroy();",
            "Byte-equivalence verification is still pending.",
        ),
        "global_state_setter_576b60.cpp": (
            "0x00576B60",
            "0x00576B6C",
            "0x00576B6D",
            "0x00576B6F",
            "0x00576B70",
            "GlobalStateObject",
            "stateField144",
            "SetStateField144(std::uint32_t value)",
            "stateField144 = value",
            "Byte-equivalence verification is still pending for the final linked image.",
        ),
        "global_state_setter_576b70.cpp": (
            "0x00576B70",
            "0x00576B7C",
            "0x00576B7D",
            "0x00576B7F",
            "0x00576B80",
            "GlobalStateObject",
            "stateField148",
            "SetStateField148(std::uint32_t value)",
            "stateField148 = value",
            "Byte-equivalence verification is still pending for the final linked image.",
        ),
        "node_chain_cleanup_421d00.cpp": (
            "0x00421D00",
            "0x00421D33",
            "0x00421D34",
            "0x00421D3F",
            "0x00421D40",
            "0x00421D80",
            "0x006139B4",
            "RenderManagerLinkedNode",
            "node->next",
            "nextNode",
            "DrainAndClearNodeChain()",
            "nodeChain374 = nullptr",
            "Byte-equivalence verification is still pending.",
        ),
        "terrain_layer_destructor_422fc0.cpp": (
            "0x00422FC0",
            "0x00423048",
            "0x00423049",
            "0x0042304F",
            "0x00423050",
            "0x006139B4",
            "TerrainLayer::Destroy()",
            "primaryArray",
            "secondaryArray",
            "elementCount",
            "index < elementCount",
            "primaryArray[index] != nullptr",
            "primaryArray != nullptr",
            "auxiliaryArray058",
            "auxiliaryArray05C",
            "auxiliaryArray060",
            "auxiliaryArray06C",
            "ReleaseMemory_006139B4(primaryArray[index])",
            "Byte-equivalence verification is still pending.",
        ),
        "shared_base_registry_forget_5602e0.cpp": (
            "0x005602E0",
            "0x00560314",
            "0x00560317",
            "0x0056031F",
            "0x00560320",
            "SharedBaseRegistry::ClearReferencesToObject",
            "reference004",
            "reference008",
            "reference00C",
            "reference010",
            "reference01C",
            "if (reference010 == object)",
            "if (reference004 == object)",
            "if (reference008 == object)",
            "if (reference00C == object)",
            "if (reference01C == object)",
            "The sentinel at +0x14 and the count at",
            "+0x18 are not modified.",
            "Byte-equivalence verification is still pending.",
        ),
        "input_capture_release_562850.cpp": (
            "0x00562850",
            "0x00562882",
            "0x00562883",
            "0x0056288F",
            "0x00562890",
            "0x007861B8",
            "0x00553EA0",
            "0x004370B0",
            "0x0063539C",
            "SharedBaseObject",
            "ReleaseCapturedInput()",
            "capturedInput068 == nullptr",
            "SharedBaseRegistry_007861B8.GetActiveObject() == this",
            "SetActiveObject(nullptr)",
            "Import_ReleaseCapture_0063539C()",
            "capturedInput068 = nullptr;",
            "Byte-equivalence verification is still pending.",
        ),
        "shared_base_registry_get_active_object_553ea0.cpp": (
            "0x00553EA0",
            "0x00553EA3",
            "0x00553EA4",
            "0x00553EAF",
            "0x00553EB0",
            "SharedBaseRegistry",
            "reference004",
            "GetActiveObject()",
            "return reference004;",
            "Callable code is 4 bytes",
            "Final linked-image placement remains pending.",
        ),
        "shared_base_registry_set_active_object_4370b0.cpp": (
            "0x004370B0",
            "0x004370B9",
            "0x004370BA",
            "0x004370BF",
            "0x004370C0",
            "SharedBaseRegistry",
            "reference004",
            "SetActiveObject(SharedBaseObject *object)",
            "reference004 = object;",
            "Callable code is 10 bytes",
            "Final linked-image placement remains pending.",
        ),
        "shared_base_name_438f30.cpp": (
            "0x00438F30",
            "0x00438F33",
            "0x00438F34",
            "0x00438F3F",
            "0x00438F40",
            "SharedBaseObject::GetSharedBaseName()",
            "sharedBaseName",
            "return sharedBaseName;",
            "8B 41 1C C3",
            "Final linked-image placement remains pending.",
        ),
        "shared_base_registry_remove_560290.cpp": (
            "0x00560290",
            "0x005602D7",
            "0x005602D9",
            "0x005602DA",
            "0x005602DF",
            "0x005602E0",
            "0x00560600",
            "0x006139B4",
            "SharedBaseRegistry::RemoveNodeByName",
            "ReleaseMemory_006139B4",
            "name == nullptr",
            "FindNodeByName(name)",
            "--nodeCount018",
            "node->previous->next = node->next",
            "node->next->previous = node->previous",
            "ReleaseMemory_006139B4(node)",
            "return 0;",
            "return 1;",
            "Byte-equivalence verification is still pending.",
        ),
        "shared_base_registry_contains_560570.cpp": (
            "0x00560570",
            "0x00560598",
            "0x0056059A",
            "0x0056059B",
            "0x0056059F",
            "0x005605A0",
            "0x00438F30",
            "0x00560600",
            "SharedBaseRegistry::ContainsObject",
            "object == nullptr",
            "GetSharedBaseName()",
            "FindNodeByName(name)",
            "return 0;",
            "return 1;",
            "Byte-equivalence verification is still pending.",
        ),
        "doubly_linked_object_detach_561180.cpp": (
            "0x00561180",
            "0x005611D6",
            "0x005611D8",
            "0x005611D9",
            "0x005611DF",
            "0x005611E0",
            "DoublyLinkedObjectList",
            "DoublyLinkedObjectList::DetachNode",
            "objectReference03C",
            "first058",
            "last05C",
            "first058 == node",
            "last05C == node",
            "node->previous != nullptr",
            "node->next != nullptr",
            "objectReference03C == nodeObject",
            "node->previous = nullptr;",
            "node->next = nullptr;",
            "objectReference03C = nullptr;",
            "Byte-equivalence verification is still pending.",
        ),
        "shared_base_object_destroy_560f60.cpp": (
            "0x00560F60",
            "0x00561004",
            "0x00561005",
            "0x0056100F",
            "0x00561010",
            "0x007861B8",
            "0x00560290",
            "0x005602E0",
            "0x00560570",
            "0x00562850",
            "0x00438F30",
            "0x00561180",
            "0x006139B4",
            "0x00635034",
            "0x00642A90",
            "SharedBaseObject::Destroy()",
            "ReleaseCapturedInput()",
            "SharedBaseRegistry_007861B8.ContainsObject(this) != 0",
            "SharedBaseRegistry_007861B8.RemoveNodeByName(name)",
            "SharedBaseRegistry_007861B8.ClearReferencesToObject(this)",
            "list->DetachNode(node)",
            "ReleaseMemory_006139B4(node)",
            "Import_DeleteObject_00635034(gdiObject)",
            "owner->Method020(2)",
            "ReleaseMemory_006139B4(const_cast<char16_t *>(sharedBaseName))",
            "Byte-equivalence verification is still pending.",
        ),
        "shared_base_registry_find_560600.cpp": (
            "0x00560600",
            "0x005606A3",
            "0x005606A4",
            "0x005606AD",
            "0x005606AF",
            "0x005606B0",
            "0x00438F30",
            "SharedBaseRegistry::FindNodeByName",
            "CompareSharedBaseNames",
            "name == nullptr",
            "node != sentinel014",
            "node = node->next",
            "node->object->GetSharedBaseName()",
            "return node;",
            "return nullptr;",
            "Byte-equivalence verification is still pending.",
        ),
        "shared_base_registry_select_object_560320.cpp": (
            "0x00560320",
            "0x00560364",
            "0x0056036E",
            "0x00560370",
            "0x00560600",
            "0x005606B0",
            "SharedBaseRegistry::SelectObjectByName",
            "FindNodeByName(name)",
            "reference004 != nullptr",
            "reference004->ReleaseCapturedInput()",
            "reference00C = nullptr",
            "reference008 = nullptr",
            "SelectObject(node->object, postSelection);",
            "return 0;",
            "return 1;",
            "Byte-equivalence verification is still pending.",
        ),
        "shared_base_registry_select_object_5606b0.cpp": (
            "0x005606B0",
            "0x0056070A",
            "0x0056070D",
            "0x00560710",
            "0x00560490",
            "0x005604BB",
            "0x005604BC",
            "0x005604C0",
            "0x004392D0",
            "0x006352B4",
            "0x007911D8",
            "Import_UpdateWindow_006352B4",
            "using SharedBaseCallback = void (SharedBaseObject::*)(std::uint32_t) const;",
            "static_assert(sizeof(SharedBaseCallback) >= sizeof(void *));",
            "alignas(SharedBaseCallback) unsigned char callbackStorage[",
            "std::memcpy(callbackStorage, &vtableEntry, sizeof(vtableEntry));",
            "SharedBaseRegistry::SelectObject",
            "object->field004 = oldObject;",
            "InvokeSharedBaseCallback(oldObject, 0xD0, 0);",
            "reference010 = object;",
            "InvokeSharedBaseCallback(object, 0xD0, 1);",
            "InvokeSharedBaseCallback(object, 0x20, 2);",
            "Import_UpdateWindow_006352B4(WindowHandle_007911D8)",
            "RefreshObjectSelection();",
            "selectedObject->field008 = priorObject;",
            "reference00C = selectedObject;",
            "Byte-equivalence verification is still pending.",
        ),
        "shared_base_registry_delete_object_560510.cpp": (
            "0x00560510",
            "0x00560569",
            "0x0056056C",
            "0x00560570",
            "0x00560600",
            "0x006139B4",
            "SharedBaseRegistry::DeleteObjectByName",
            "FindNodeByName(name)",
            "--nodeCount018",
            "node->previous->next = node->next",
            "node->next->previous = node->previous",
            "DeletingDestroyCallback",
            "static_assert(sizeof(DeletingDestroyCallback) >= sizeof(void *));",
            "alignas(DeletingDestroyCallback) unsigned char callbackStorage[",
            "(node->object->*deletingDestroy)(1);",
            "ReleaseMemory_006139B4(node)",
            "return 0;",
            "return 1;",
            "Byte-equivalence verification is still pending.",
        ),
        "shared_base_registry_find_object_5601e0.cpp": (
            "0x005601E0",
            "0x005601F5",
            "0x005601F8",
            "0x00560200",
            "0x00560600",
            "SharedBaseRegistry::FindObjectByName",
            "FindNodeByName(name)",
            "node->object",
            "return nullptr;",
            "Byte-equivalence verification is still pending.",
        ),
        "render_owned_object_pointer_release_4d6e30.cpp": (
            "0x004D6E30",
            "0x004D6E79",
            "0x004D6E7F",
            "0x004D6E80",
            "0x006139B4",
            "RenderOwnedObject::ReleasePointerList()",
            "primaryArray",
            "secondaryArray",
            "elementCount",
            "index < elementCount",
            "primaryArray[index] != nullptr",
            "primaryArray != nullptr",
            "secondaryArray != nullptr",
            "ReleaseMemory_006139B4(primaryArray[index])",
            "No field is cleared.",
            "Byte-equivalence verification is still pending.",
        ),
        "render_owned_object_destructor_4d70f0.cpp": (
            "0x004D70F0",
            "0x004D714B",
            "0x004D714C",
            "0x004D714F",
            "0x004D7150",
            "0x006139B4",
            "RenderOwnedObject::Destroy()",
            "allocatedArrays03C",
            "allocation != nullptr",
            "ReleaseMemory_006139B4(allocation)",
            "ReleasePointerList()",
            "No field is cleared.",
            "Byte-equivalence verification is still pending.",
        ),
        "dynamic_slp_destructor_4db110.cpp": (
            "0x004DB110",
            "0x004DB16C",
            "0x004DB170",
            "0x004DB380",
            "0x006139B4",
            "0x00543950",
            "0x004DC160",
            "0x006137BE",
            "DestroyFrameAt(static_cast<std::uint32_t>(index))",
            "format == 1",
            "format == 0",
            "frameCount > 0",
            "allocation != nullptr",
            "frameArray != nullptr",
            "Destroy()",
        ),
        "dynamic_slp_frame_cleanup_4dc160.cpp": (
            "0x004DC160",
            "0x004DC1B2",
            "0x004DC1C0",
            "0x004DC660",
            "0x006137BE",
            "FreeMemory_006137BE",
            "DestroyFrameAt",
            "resource00c",
            "resource010",
            "return true",
            "return false",
        ),
        "dynamic_slp_4db010.cpp": (
            "0x004DB010",
            "0x004DB104",
            "0x004DB110",
            "0x006146C3",
            "AllocateMemory_006146C3",
            "TerrainTemplate",
            "DynamicSlp",
            "ConstructFromTerrainTemplate",
            "0x322e304eu",
            '"Dynamically GeneratedSLP"',
            "0x40",
            "0x20",
            "0x14",
            "0x18",
            "0x1C",
            "pixelDataSize",
            "firstTable",
            "secondTable",
            "frameTable",
            "frameCount",
            "Byte-equivalence verification is still pending.",
        ),
        "render_data_cleanup_419610.cpp": (
            "0x00419610",
            "0x004197C7",
            "0x004197D0",
            "0x006137BE",
            "0x00586640",
            "0x004DB110",
            "FreeMemory_006137BE",
            "CleanupRenderSupport_00586640",
            "0x006139B4",
            "0x00543950",
            "0x384",
            "0x3AC",
            "0x3F0",
            "0x478",
            "0x4C0",
            "0x560",
            "0x564",
            "0xBE8",
            "0xBEC",
            "0xBF0",
            "0x110",
            "ReleaseRenderData",
        ),
        "render_data_loader_418f30.cpp": (
            "0x00418F30",
            "0x004193F6",
            "0x00419400",
            "0x00542B70",
            "0x00542CE0",
            "0x00542D10",
            "0x00542DD0",
            "0x00542EA0",
            "0x004DB010",
            "AllocateMemory_006137B0",
            "FreeMemory_006137BE",
            "RenderDataLoadedFlag_00683CC0",
            "RenderDataTablePointer_00683C80",
            "0x110",
            "0x8000",
            "0x14",
            "0x18",
            "0x1C",
            "0xB24",
            "0xBE4",
            "viewIcmMaps",
            "terrainTemplates",
            "filterMapBlocks",
            "loqMapBlocks",
            "lightMapBlocks",
            "patternMaskBlocks",
            "blendGroups",
            "blendCoordinates",
            "layerCount",
            "layerTable",
            "layerRows",
            "activeLayers",
            '"DATA\\\\VIEW_ICM.DAT"',
            "terrainTemplates[0]",
            "ConstructFromTerrainTemplate",
            '"DATA\\\\STEMPLET.DAT"',
            '"DATA\\\\FilterMaps.dat"',
            '"DATA\\\\LightMaps.dat"',
            '"DATA\\\\PatternMasks.dat"',
            '"DATA\\\\blendomatic.dat"',
            '"DATA\\\\LoqMaps.dat"',
        ),
        "full_map_mode_419e40.cpp": (
            "0x00419E40",
            "0x00419E60",
            "+0x338",
        ),
        "active_render_target_419f40.cpp": (
            "0x00419F40",
            "+0x338",
            "+0x33C",
            "+0x20",
        ),
        "full_map_buffer_419e60.cpp": (
            "0x00419E60",
            "0x005A2250",
            "0x005A24D0",
            "0x006137B0",
            '"Full Map Buffer"',
        ),
        "full_map_buffer_419f00.cpp": (
            "0x00419F00",
            "0x005A2390",
            "0x006137BE",
            "0x338",
        ),
        "terrain_buffer_41a440.cpp": (
            "0x0041A440",
            "0x005A2390",
            "0x006137BE",
            "0x344",
        ),
        "terrain_buffer_41a470.cpp": (
            "0x0041A470",
            "0x00422EF0",
            "0x00422FC0",
            "0x004231A0",
            "0x005A2250",
            "0x005A24D0",
            "0x005A2840",
            "0x005A2EE0",
            "0x006137B0",
            "0x006137BE",
            "0x208",
            "0x7c",
            '"Terrain Buffer"',
        ),
    }
    expected_ui_sources = {
        "technology_tree_state_447950_5b1960.cpp": (
            "0x00447950",
            "0x0058F550",
            "0x005D92E0",
            "0x005EAE80",
            "0x005EAE90",
            "0x005E7380",
            "0x005E7450",
            "0x005B1960",
            "0x007912A0",
            "TechnologyTreeStatePointer_007912A0",
            "state->catalog12AC",
            "TechnologyTreeCatalog::FindEntry",
            "TechnologyTreeQueryObject::IsState4",
            "TechnologyTreeStateObject::GetField9B1",
            "TechnologyTreeStateObject::GetField9B2",
            "TechnologyTreeStateObject::RefreshIfAllowed",
            "TechnologyTreeStateObject::UpdateFieldB44",
            "TechnologyTreeStateObject::InvokeCallbackSlot18",
            "category == 0x2B",
            "argument004 == 0x1B",
            "FindEntry(\n        1,",
            "static_cast<std::uint8_t>(match010)",
            "static_cast<std::uint8_t>(match00C)",
            "static_cast<std::uint8_t>(match014)",
            "UpdateFieldB44(0, 0)",
            "SelectObjectByName(screenName, nullptr)",
            "DeleteObjectByName(",
            "OneButtonTechTreeScreenName_0066F310",
            "Byte-equivalence verification is still pending.",
        ),
        "one_button_tech_tree_command_5af0c0.cpp": (
            "0x005AF0C0",
            "0x005AF11D",
            "0x0051DCB0",
            "0x0051DCB2",
            "0x0051DCB5",
            "0x0051DCC0",
            "0x007861B8",
            "0x0066F310",
            "0x00560320",
            "0x00560510",
            "0x17D3",
            "OneButtonTechTreeScreen::DispatchCommand",
            "screenObject->GetSharedBaseName()",
            "SharedBaseRegistry_007861B8.SelectObjectByName(screenName, nullptr)",
            "SharedBaseRegistry_007861B8.DeleteObjectByName(",
            "using CommandCallback =",
            "static_assert(sizeof(CommandCallback) >= sizeof(void *));",
            "alignas(CommandCallback) unsigned char callbackStorage[",
            "return DispatchCommandFallback(command, argument);",
            "Byte-equivalence verification is still pending.",
        ),
    }

    expected_performance_sources = {
        "game_session_performance_5e8f70.cpp": (
            "0x005E8F70",
            "0x005E8FFE",
            "0x005E9000",
            "0x005E9011",
            "0x005E9020",
            "0x005E903C",
            "0x005DBBB0",
            "0x005DBC39",
            "0x005DBC60",
            "0x005DBC85",
            "0x005DBC86",
            "0x005DBC90",
            "0x0061442B",
            "0x00680EA8",
            "0x006352C8",
            "0x006137B0",
            "0x006137BE",
            "0x005246A0",
            "Import_SetWindowTextA_006352C8",
            "GameSessionObject::FormatPerformanceText",
            "GameSessionObject::SetWindowText",
            "GameSessionObject::SubmitHostOptions",
            "HostOptions::SetOptions",
            "HostOptions::Clear",
            "sampleCount == 0 ? 1 : sampleCount",
            "frameCount / divisor",
            "renderTime / divisor",
            "viewTime / divisor",
            "mapTime / divisor",
            "screenTime / divisor",
            "updateTime / divisor",
            "soundTime / divisor",
            "miscellaneousTime / divisor",
            "otherTime / divisor",
            "totalTime / divisor",
            "std::snprintf",
            "hostOptions == nullptr",
            "return reinterpret_cast<std::int32_t>(this);",
            "optionsBuffer,",
            "size > kMaxHostOptionsSize",
            "Clear();",
            "options == nullptr || size == 0",
            "broadcastTarget != nullptr",
            "needsBroadcast = 1",
            "optionsData == nullptr",
            "optionsDataSize = 0",
            "FreeMemory_006137BE(optionsData)",
            "optionsData = nullptr",
            "longest possible text is exactly 161 bytes",
            "well below the 0x100 destination capacity",
            "Byte-equivalence verification is still pending.",
        ),
    }

    expected_memory_sources = {
        "virtual_memory_decommit_543950.cpp": (
            "0x005438D0",
            "0x0054394F",
            "0x00543950",
            "0x00543970",
            "0x0054397F",
            "0x00543980",
            "0x00543A00",
            "0x006350E8",
            "Import_VirtualFree_006350E8",
            "size <= 0",
            "kMemDecommit = 0x4000",
            "Byte-equivalence verification is still pending.",
        ),
        "release_memory_6139b4.cpp": (
            "0x006139B4",
            "0x006139E2",
            "0x006139E3",
            "0x006139E4",
            "0x006178C8",
            "FindSmallBlockHeader_006178C8",
            "0x006178F3",
            "ReleaseSmallBlock_006178F3",
            "0x0079314C",
            "CrtProcessHeap_00679314C",
            "0x00635250",
            "Import_HeapFree_00635250",
            "pointer == nullptr",
            "smallBlockHeader != nullptr",
            "flags zero",
            "Byte-equivalence verification is still pending.",
        ),
    }

    expected_core_sources = {
        "sub_list_lifecycle_005fd970_005fdbdf.cpp": (
            "0x005FD970",
            "0x005FDBDF",
            "0x005FD970",
            "0x005FD9B0",
            "0x005FD9D0",
            "0x005FDA00",
            "0x005FDA30",
            "0x005FDB90",
            "0x005FDBE0",
            "0x005FDE90",
            "0x005FDF10",
            "0x00649908",
            "0x006137BE",
            "0x00542850",
            "0x00601510",
            "0x004D13A0",
            "SubList *SubList::Construct005FD970",
            "SubList *SubList::Construct005FD9D0",
            "void SubList::Teardown005FDA00()",
            "SubList *SubList::DeletingDestroy005FD9B0",
            "int SubList::StreamSetup005FDA30",
            "int SubList::PlayerSetup005FDB90",
            "CallSubListCreateSubList_005FDBE0",
            "CallSubListField10Method_005FDE90",
            "CallSubListField14Method_005FDF10",
            "CallSubListItemDeletingDestroy",
            "ReadGuardedBytes_00542850",
            "LoadSubListItems_00601510",
            "ResolveEntityByIndex_004D13A0",
            "kUnsetValue = -1",
            "kDeletingFlagBit = 1U",
            "kItemDeletingFlags = 1U",
            "11.76f",
            "9.92f",
            "m_field18 = kUnsetValue;",
            "m_field1C = kUnsetValue;",
            "m_field3D = 0;",
            "m_field34 = nullptr;",
            "m_field10 = field10 == -1 ? 0 : field10;",
            "m_field14 = field14 == -1 ? 0 : field14;",
            "Byte-equivalence verification is still pending.",
        ),
        "sub_list_collection_005fdbe0_005fdddf.cpp": (
            "0x005FDBE0",
            "0x005FDDDF",
            "0x005FDC2D",
            "0x005FDC41",
            "0x005FDC50",
            "0x005FDCA0",
            "0x005FDDD0",
            "0x006137B0",
            "0x006014B0",
            "0x0064A140",
            "0x004D1380",
            "0x00601580",
            "0x006015A0",
            "0x00542AA0",
            "void *SubList::CreateSubList_005FDBE0(void *)",
            "void SubList::ResolveReferencesAndRefreshItems_005FDC50()",
            "void SubList::Serialize_005FDCA0(void *serializer)",
            "short SubList::GetField4LowWord_005FDDD0()",
            "AllocateMemory_006137B0(kCollectionSize)",
            "ConstructSubListCollection_006014B0(collection, m_field8)",
            "ResolveReferencedObject_004D1380(m_field8, serializedReference)",
            "IterateSubListCollection_00601580(m_field34)",
            "SerializeSubListCollection_006015A0(m_field34, serializationToken)",
            "TransferSerializationData_00542AA0",
            "kCollectionSize = 0x0C",
            "kMissingReference = 0xFFFFFFFFu",
            "kReferenceIdentifierTransferSize = 2",
            "m_field18 = static_cast<int>(referencedObject->identifier);",
            "m_field1C = static_cast<int>(referencedObject->identifier);",
            "Byte-equivalence verification is still pending.",
        ),
        "sub_list_targets_005fddf0_005fdf8f.cpp": (
            "0x005FDDF0",
            "0x005FDF8F",
            "0x005FDE00",
            "0x005FDE40",
            "0x005FDE90",
            "0x005FDF10",
            "0x00649908",
            "0x00411460",
            "kMinimumInvalidTargetState = 7",
            "kNullTargetIdentifier = -1",
            "std::int32_t TargetField(void *target)",
            "void *TargetPointer(std::int32_t fieldValue)",
            "bool TargetIsEligibleForInvalidation(void *target)",
            "void *ResolveStoredTarget(PCSubListStreamContext *context, std::int32_t identifier)",
            "void StoreTarget(std::int32_t &targetField, std::int32_t &identifierField, void *target, void *context, std::uint16_t word04)",
            "bool SubList::ReturnFalseTwoArguments_005FDDF0(void *, void *)",
            "bool SubList::InvalidateTargets_005FDE00()",
            "bool SubList::InvalidateTargetsAndEvaluateCollection_005FDE40()",
            "void SubList::SetField10_005FDE90(void *target)",
            "void SubList::SetField14_005FDF10(void *target)",
            "CallSubListSetField10Method_005FDE90(this, nullptr)",
            "CallSubListSetField14Method_005FDF10(this, nullptr)",
            "ResolveTargetById_00411460(resolverSource->lookupContextAt8C, identifier)",
            "InvokeTargetDetachMethodD0(resolvedTarget, m_field8)",
            "InvokeTargetAttachMethodCC(target, context, word04, 0)",
            "TargetIsEligibleForInvalidation(TargetPointer(m_field10))",
            "TargetIsEligibleForInvalidation(TargetPointer(m_field14))",
            "CallSubListFirstCollectionItemMethod_005FDE40(collection->firstItemAt08)",
            "StoreTarget(m_field10, m_field18, target, m_field8, m_field4_short)",
            "StoreTarget(m_field14, m_field1C, target, m_field8, m_field4_short)",
            "Byte-equivalence verification is still pending.",
        ),
        "sub_list_master_notification_005fdf90_005fe06f.cpp": (
            "0x005FDF90",
            "0x005FE06F",
            "SubList target-notification method func_0013C0D0",
            "world `+0xFC`",
            "collection pointer is not checked for null",
            "signed 16-bit count",
            "current master identifier",
            "last loaded candidate",
            "+0x40 still produces a player notification",
            "void SubList::UpdateMaster_005FDF90(void *world)",
            "reinterpret_cast<PCSubListMasterWorld *>(world)->masterObjectsAtFC",
            "static_cast<std::int32_t>(masterObjects->countAt08) - 1",
            "*reinterpret_cast<const std::uint16_t *>(currentMasterBytes + "
            "offsetof(PCSubListMasterRecord, identifierAt06))",
            "masterObjects->recordsAt04[index]",
            "notification = record->candidateAt34;",
            "notification = record->candidateAt38;",
            "notification = record->candidateAt3C;",
            "notification = record->candidateAt40;",
            "CallPlayerNotificationMethod4C_005FDF90(player, notification)",
            "CallSubListEventMethod44_005FDF90(this, world, currentMaster, record)",
            "CallSubListCollectionEventMethod1C_005FDF90(m_field34, world, currentMaster, record)",
            "m_field30 = record;",
            "Byte-equivalence verification is still pending.",
        ),
        "sub_list_action_name_accessors_005fe070_005fe1cf.cpp": (
            "0x005FE070",
            "0x005FE1CF",
            "SubList::func_0013C260",
            "0x005FE148",
            '"None"',
            '"Done"',
            '"Wait"',
            '"Search"',
            '"Goto"',
            '"Goto2"',
            '"Work"',
            '"Work2"',
            '"Return"',
            '"Turn"',
            '"Delay"',
            '"Move"',
            '"Attack"',
            '"Failed"',
            '"Invalidated"',
            '"MoveNoSearch"',
            "void CopySelectedActionName(void *destination, const char *source)",
            "std::strlen(source) + 1",
            "std::memcpy(destination, source, lengthIncludingTerminator)",
            "void SubList::GetActionName_005FE070(void *destination)",
            "float SubList::GetField20Float_005FE190()",
            "float SubList::GetField24Float_005FE1A0()",
            "float SubList::GetField28Float_005FE1B0()",
            "void SubList::SetField3C_005FE1C0(std::uint8_t value)",
            "m_field3C = value;",
            "Byte-equivalence verification is still pending.",
        ),
        "sub_list_action_setter_005fe2d0.cpp": (
            "0x005FE2D0",
            "0x005FE47F",
            "Action 2 is Wait",
            "Actions 4 and 11 are Search and Move",
            "0x006015E0",
            "context +0x04",
            "world +0x18",
            "global +0x424",
            "owner +0x74",
            "0x0057EE00",
            "0x0057B7E0",
            "0x44",
            "0x005FFCA0",
            "master +0x34",
            "world +0x18",
            "RET 0x18",
            "0x00649E90",
            "0x00601C20",
            "0x005FE1C0",
            "0.3f",
            "+0x20",
            "+0x24",
            "+0x28",
            "+0x38",
            "+0x40",
            "vtable slot +0x5C",
            "Byte-equivalence verification is still pending.",
        ),
        "sub_list_move_wait_selector_005fe280.cpp": (
            "0x005FE280",
            "0x005FE2CF",
            "0x006499EC",
            "0x005FE2D0",
            "0x006355C8",
            "FCOMP DWORD PTR [0x006355C8]",
            "The constant is 0.0f",
            "allows negative zero",
            "rejecting values less than zero and unordered values",
            "std::isgreaterequal(m_field20_float, 0.0f)",
            "std::isgreaterequal(m_field24_float, 0.0f)",
            "CallSubListSetAction_005FE2D0(this, canMove ? 11 : 2)",
            "Byte-equivalence verification is still pending.",
        ),
        "sub_list_target_resolvers_constructors_005fe1d0_005fe27f.cpp": (
            "0x005FE1D0",
            "0x005FE27F",
            "func_0013C470",
            "func_0013C4B0",
            "0x00411460",
            "0x005FD970",
            "0x005FD9D0",
            "0x006499EC",
            "void *ResolveStoredTarget(WorldContainer *contextField, std::int32_t identifier)",
            "ResolveTargetById_00411460(resolverSource->lookupContextAt8C, identifier)",
            "void *SubList::ResolveField18Target_005FE1D0()",
            "void *SubList::ResolveField1CTarget_005FE1F0()",
            "SubList *SubList::ConstructDerivedSubList_005FE210(void *argument04, void *argument08)",
            "CallSubListConstruct005FD970(this, argument04, argument08, 1)",
            "SubList *SubList::ConstructDerivedParameterSubList_005FE240(void *argument04, std::uint32_t argument008, std::uint32_t argument00C,",
            "std::uint32_t argument010, std::uint32_t argument014)",
            "CallSubListConstruct005FD9D0(this, argument04, 1)",
            "m_field30 = reinterpret_cast<void *>(static_cast<std::uintptr_t>(argument008));",
            "m_field24 = static_cast<std::int32_t>(argument010);",
            "m_field20 = static_cast<std::int32_t>(argument00C);",
            "m_field28 = static_cast<std::int32_t>(argument014);",
            "Byte-equivalence verification is still pending.",
        ),
        "game_world_accessors_43e320.cpp": (
            "0x0043E320",
            "0x0043E367",
            "0x0043E370",
            "0x0043E3B7",
            "0x0043E3C0",
            "0x0043E3C6",
            "0x007861B8",
            "0x0066F050",
            "mode == 4 || mode == 6 || mode == 5",
            "reference1820->field1070",
            "reference1820->field1074",
            "FindObjectByName(ScenarioEditorScreen_0066F050)",
            "->field90c",
            "->field910",
            "subStructure1b34",
            "Byte-equivalence",
            "verification is still pending.",
        ),
    }

    source_groups = {
        "render": (render_root, expected_sources),
        "memory": (memory_root, expected_memory_sources),
        "core": (core_root, expected_core_sources),
        "ui": (ui_root, expected_ui_sources),
        "performance": (performance_root, expected_performance_sources),
        "ai": (ai_root, expected_ai_sources),
    }
    for group_name, (source_root, grouped_sources) in source_groups.items():
        for filename, required_tokens in grouped_sources.items():
            source_path = source_root / filename
            assert source_path.is_file(), (group_name, filename)

            source = source_path.read_text(encoding="utf-8")
            normalized_source = " ".join(source.split())
            for token in required_tokens:
                assert token in source, (group_name, filename, token)
            exact_callable_patterns = (
                "8B 41 1C C3",
                "8B 41 04 C3",
                "8B 44 24 04 89 41 04 C2 04 00",
            )
            if any(pattern in normalized_source for pattern in exact_callable_patterns):
                assert (
                    "Final linked-image placement remains pending."
                    in normalized_source
                ), (group_name, filename)
            else:
                assert (
                    "Byte-equivalence verification is still pending"
                    in normalized_source
                ), (group_name, filename)

    abi_header_path = memory_root / "win32_abi.h"
    assert abi_header_path.is_file()
    abi_header = abi_header_path.read_text(encoding="utf-8")
    for token in (
        "PC_WINAPI",
        "__stdcall",
        "__attribute__((stdcall))",
    ):
        assert token in abi_header, token

    header_path = render_root / "render.h"
    assert header_path.is_file()
    core_header_path = core_root / "game_world.h"
    assert core_header_path.is_file()
    header = header_path.read_text(encoding="utf-8")
    core_header = core_header_path.read_text(encoding="utf-8")
    ui_header_path = ui_root / "one_button_tech_tree.h"
    assert ui_header_path.is_file()
    performance_header_path = (
        performance_root / "game_session.h"
    )
    ai_header_path = ai_root / "ai_object_identity.h"
    strategy_header_path = ai_root / "strategy_ai.h"
    tactical_header_path = ai_root / "tactical_ai.h"
    trade_header_path = ai_root / "trade_ai.h"
    inf_header_path = ai_root / "inf_ai.h"
    conai_header_path = ai_root / "conai.h"
    diplomacy_header_path = ai_root / "diplomacy_ai.h"
    emotional_header_path = ai_root / "emotional_ai.h"
    resource_header_path = ai_root / "resource_ai.h"
    assert performance_header_path.is_file()
    assert ai_header_path.is_file()
    assert strategy_header_path.is_file()
    assert tactical_header_path.is_file()
    assert trade_header_path.is_file()
    assert inf_header_path.is_file()
    assert conai_header_path.is_file()
    assert diplomacy_header_path.is_file()
    assert emotional_header_path.is_file()
    assert resource_header_path.is_file()
    ui_header = ui_header_path.read_text(encoding="utf-8")
    performance_header = performance_header_path.read_text(
        encoding="utf-8"
    )
    ai_header = ai_header_path.read_text(encoding="utf-8")
    strategy_header = strategy_header_path.read_text(encoding="utf-8")
    tactical_header = tactical_header_path.read_text(encoding="utf-8")
    trade_header = trade_header_path.read_text(encoding="utf-8")
    inf_header = inf_header_path.read_text(encoding="utf-8")
    conai_header = conai_header_path.read_text(encoding="utf-8")
    diplomacy_header = diplomacy_header_path.read_text(encoding="utf-8")
    emotional_header = emotional_header_path.read_text(encoding="utf-8")
    resource_header = resource_header_path.read_text(encoding="utf-8")
    for token in (
        'struct ConAIObject',
        'offsetof(ConAIObject, field6C) == 0x06C',
        'offsetof(ConAIObject, field70) == 0x070',
        'offsetof(ConAIObject, field74) == 0x074',
        'offsetof(ConAIObject, field78) == 0x078',
        'offsetof(ConAIObject, field7C) == 0x07C',
        'sizeof(ConAIObject) == 0x80',
        'struct ConAIComponent : AIObjectIdentity',
        'Construct005FADA0(std::uint32_t ownerId, std::uint32_t argument008)',
        'DeletingDestroy005FAEA0(std::uint32_t deletingFlags)',
        'ScalarDestroy005FB3D0()',
        'offsetof(ConAIComponent, fieldF0) == 0x0F0',
        'offsetof(ConAIComponent, fieldF4) == 0x0F4',
        'offsetof(ConAIComponent, field174) == 0x174',
        'offsetof(ConAIComponent, field178) == 0x178',
        'offsetof(ConAIComponent, field1F8) == 0x1F8',
        'sizeof(ConAIComponent::field1F8) == 0x104',
        'offsetof(ConAIComponent, field2FC) == 0x2FC',
        'offsetof(ConAIComponent, field300) == 0x300',
        'offsetof(ConAIComponent, field304) == 0x304',
        'offsetof(ConAIComponent, field308) == 0x308',
        'offsetof(ConAIComponent, field30C) == 0x30C',
        'offsetof(ConAIComponent, field310) == 0x310',
        'sizeof(ConAIComponent) == 0x314',
    ):
        assert token in conai_header, token
    for token in (
        'struct DiplomacyAIComponent : AIObjectIdentity',
        'Construct005FA470(std::uint32_t ownerId, std::uint32_t argument008)',
        'DeletingDestroy005FA4E0(std::uint32_t deletingFlags)',
        'Construct005FA500(std::uint32_t ownerId, std::uint32_t streamDescriptor)',
        'ScalarDestroy005FA5C0()',
        'offsetof(DiplomacyAIComponent, fieldF0) == 0x0F0',
        'offsetof(DiplomacyAIComponent, fieldF4) == 0x0F4',
        'sizeof(DiplomacyAIComponent::fieldF4) == 0x28',
        'offsetof(DiplomacyAIComponent, field11C) == 0x11C',
        'sizeof(DiplomacyAIComponent::field11C) == 0x28',
        'offsetof(DiplomacyAIComponent, field144) == 0x144',
        'sizeof(DiplomacyAIComponent::field144) == 0x0A',
        'offsetof(DiplomacyAIComponent, reserved014E) == 0x14E',
        'sizeof(DiplomacyAIComponent::reserved014E) == 0x02',
        'offsetof(DiplomacyAIComponent, field150) == 0x150',
        'sizeof(DiplomacyAIComponent) == 0x154',
        'Any larger retail Diplomacy AI-derived',
        'fields are not modeled and may begin at or after',
    ):
        assert token in diplomacy_header, token
    for token in (
        'struct EmotionalAIComponent : AIObjectIdentity',
        'Construct005F9FB0(std::uint32_t ownerId, std::uint32_t argument008)',
        'DeletingDestroy005FA0F0(std::uint32_t deletingFlags)',
        'Construct005FA110(std::uint32_t ownerId, std::uint32_t fieldF4StreamDescriptor)',
        'ScalarDestroy005FA280()',
        'offsetof(EmotionalAIComponent, fieldF0) == 0x0F0',
        'offsetof(EmotionalAIComponent, fieldF4) == 0x0F4',
        'sizeof(EmotionalAIComponent::fieldF4) == 0x18',
        'offsetof(EmotionalAIComponent, field10C) == 0x10C',
        'sizeof(EmotionalAIComponent::field10C) == 0xB4',
        'sizeof(EmotionalAIComponent) == 0x1C0',
        'Any larger retail Emotional AI-derived',
        'fields are not modeled and may begin at or after',
    ):
        assert token in emotional_header, token
    for token in (
        'struct ResourceAIComponent : AIObjectIdentity',
        'Construct0048A030(std::uint32_t ownerId, std::uint32_t fieldF4Value, std::uint32_t unreadArgument00C,',
        'std::uint32_t unreadArgument010, std::uint32_t unreadArgument014, std::uint32_t unreadArgument018);',
        'DeletingDestroy0048A070(std::uint32_t deletingFlags)',
        'Construct0048A090(std::uint32_t ownerId, std::uint32_t fieldF4StreamDescriptor)',
        'ScalarDestroy0048A110()',
        'offsetof(ResourceAIComponent, fieldF0) == 0x0F0',
        'offsetof(ResourceAIComponent, fieldF4) == 0x0F4',
        'sizeof(ResourceAIComponent) == 0x0F8',
        'larger retail Resource AI-derived fields are not modeled and may begin at or after',
    ):
        assert token in resource_header, token
    for token in (
        'struct InfAIComponent : AIObjectIdentity',
        'Construct005F6FA0(std::uint32_t ownerId, std::uint32_t argument008)',
        'DeletingDestroy005F6FD0(std::uint32_t deletingFlags)',
        'ScalarDestroy005F6FF0()',
        'sizeof(InfAIComponent) == sizeof(AIObjectIdentity)',
        'larger retail InfAI-derived object begins at +0xF0',
    ):
        assert token in inf_header, token
    for token in (
        'struct TradeAIComponent : AIObjectIdentity',
        'Construct005F5B90(std::uint32_t ownerId, std::uint32_t argument008)',
        'Construct005F5BF0(std::uint32_t ownerId, std::uint32_t unusedArgument008)',
        'DeletingDestroy005F5BD0(std::uint32_t deletingFlags)',
        'ScalarDestroy005F5C20()',
        'offsetof(TradeAIComponent, fieldF0) == 0x0F0',
        'sizeof(TradeAIComponent) == 0x0F4',
        'larger retail Trade AI-derived object begins at +0xF4',
    ):
        assert token in trade_header, token
    for token in (
        'struct TacticalAIComponent : AIObjectIdentity',
        'Construct005F5D90(std::uint32_t ownerId, std::uint32_t argument008)',
        'DeletingDestroy005F5DC0(std::uint32_t deletingFlags)',
        'ScalarDestroy005F5DE0()',
        'sizeof(TacticalAIComponent) == sizeof(AIObjectIdentity)',
        'larger retail Tactical AI-derived object begins at +0xF0',
    ):
        assert token in tactical_header, token
    for token in (
        'struct StrategyAIComponent : AIObjectIdentity',
        'Construct005F5DF0(std::uint32_t ownerId, std::uint32_t argument008)',
        'DeletingDestroy005F5E20(std::uint32_t deletingFlags)',
        'ScalarDestroy005F5E40()',
        'sizeof(StrategyAIComponent) == sizeof(AIObjectIdentity)',
        'larger retail Strategy AI-derived object begins at +0xF0',
    ):
        assert token in strategy_header, token
    for token in (
        ['using PCAIHistoryTimePoint = std::uint32_t;',
         'extern PCAIHistoryStream *CommonAIHistoryStream_00792A3C;',
         'extern std::int32_t CommonAIHistoryFilterOwnerId_00680A3C;',
         'OpenAIHistoryStream_006139A1',
         'CloseAIHistoryStream_00613896',
         'GetCurrentAIHistoryTime_00614159',
         'ConvertAIHistoryTime_00613FF9',
         'FormatAIHistoryTime_0061480B',
         'FormatAIHistoryText_006154AC',
         'WriteAIHistoryRecord_006144AF',
         'FlushAIHistoryStream_00617115',
         'void FreeMemory_006137BE(void *pointer)',
         'char *CopyBoundedText_00614D60(char *destination, const char *source, std::uint32_t count)',
         'offsetof(AIObjectEmbedded, vtablePointer) == 0x000)',
         'offsetof(AIObjectEmbedded, moduleTypeId) == 0x004)',
         'offsetof(AIObjectEmbedded, name) == 0x008)',
         'sizeof(AIObjectEmbedded::name) == 0x040)',
         'sizeof(AIObjectEmbedded) == 0x048)',
         'offsetof(AIObjectIdentity, baseObject) == 0x004)',
         'offsetof(AIObjectIdentity, ownerId) == 0x04C)',
         'offsetof(AIObjectIdentity, ownerName) == 0x050)',
         'sizeof(AIObjectIdentity::ownerName) == 0x040)',
         'offsetof(AIObjectIdentity, field90) == 0x090)',
         'offsetof(AIObjectIdentity, field94) == 0x094)',
         'offsetof(AIObjectIdentity, field98) == 0x098)',
         'offsetof(AIObjectIdentity, historyLoggingEnabled) == 0x09C)',
         'offsetof(AIObjectIdentity, fieldA0) == 0x0A0)',
         'offsetof(AIObjectIdentity, fieldA4) == 0x0A4)',
         'offsetof(AIObjectIdentity, fieldE4) == 0x0E4)',
         'offsetof(AIObjectIdentity, fieldE8) == 0x0E8)',
         'offsetof(AIObjectIdentity, fieldEC) == 0x0EC)',
         'sizeof(AIObjectIdentity) == 0x0F0)',
         'AIObjectEmbedded *Construct005F6100(const char *name, std::uint32_t moduleTypeId)',
         'AIObjectIdentity *Construct005F61B0(const char *name, std::uint32_t moduleTypeId, std::uint32_t ownerId, std::uint32_t unusedArgument010)',
         'AIObjectEmbedded *DeletingDestroy005F6160(std::uint32_t deletingFlags)',
         'void ScalarDestroy005F6180()',
         'AIObjectIdentity *DeletingDestroy005F6190(std::uint32_t deletingFlags)',
         'void ScalarDestroy005F6250()']
    ):
        assert token in ai_header, token
    for token in (
        "storage[0x208]",
        "sizeof(GraphicSurface) == 0x208",
        "offsetof(GlobalStateObject, stateField144) == 0x144)",
        "offsetof(GlobalStateObject, stateField148) == 0x148)",
        "SetStateField144(std::uint32_t value)",
        "SetStateField148(std::uint32_t value)",
        "offsetof(RenderManagerLinkedNode, next) == 0x00)",
        "sizeof(RenderManagerLinkedNode) == 0x04)",
        "offsetof(TerrainLayer, primaryArray) == 0x00)",
        "offsetof(TerrainLayer, secondaryArray) == 0x04)",
        "struct SharedBaseRegistryNode",
        "offsetof(SharedBaseRegistryNode, object) == 0x00)",
        "offsetof(SharedBaseRegistryNode, previous) == 0x04)",
        "offsetof(SharedBaseRegistryNode, next) == 0x08)",
        "sizeof(SharedBaseRegistryNode) == 0x0C)",
        "struct SharedBaseRegistry",
        "offsetof(SharedBaseRegistry, reference004) == 0x04)",
        "offsetof(SharedBaseRegistry, reference008) == 0x08)",
        "offsetof(SharedBaseRegistry, reference00C) == 0x0C)",
        "offsetof(SharedBaseRegistry, reference010) == 0x10)",
        "offsetof(SharedBaseRegistry, sentinel014) == 0x14)",
        "offsetof(SharedBaseRegistry, nodeCount018) == 0x18)",
        "offsetof(SharedBaseRegistry, reference01C) == 0x1C)",
        "sizeof(SharedBaseRegistry) == 0x20)",
        "struct SharedBaseObject",
        "offsetof(SharedBaseObject, vtablePointer) == 0x00)",
        "offsetof(SharedBaseObject, left) == 0x0C)",
        "offsetof(SharedBaseObject, top) == 0x10)",
        "offsetof(SharedBaseObject, width) == 0x14)",
        "offsetof(SharedBaseObject, height) == 0x18)",
        "offsetof(SharedBaseObject, sharedBaseName) == 0x1C)",
        "offsetof(SharedBaseObject, primaryRenderTarget) == 0x20)",
        "offsetof(SharedBaseObject, linkedObjectList040) == 0x40)",
        "offsetof(SharedBaseObject, linkedObjectNode054) == 0x54)",
        "offsetof(SharedBaseObject, field058) == 0x58)",
        "offsetof(SharedBaseObject, capturedInput068) == 0x68)",
        "offsetof(SharedBaseObject, gdiObject08C) == 0x8C)",
        "sizeof(SharedBaseObject) == 0xF8)",
        "struct RenderManager : SharedBaseObject",
        "offsetof(TerrainLayer, elementCount) == 0x08)",
        "offsetof(TerrainLayer, elementCapacity) == 0x0C)",
        "offsetof(TerrainLayer, auxiliaryArray058) == 0x58)",
        "offsetof(TerrainLayer, auxiliaryArray05C) == 0x5C)",
        "offsetof(TerrainLayer, auxiliaryArray060) == 0x60)",
        "offsetof(TerrainLayer, auxiliaryArray06C) == 0x6C)",
        "sizeof(TerrainLayer) == 0x7C)",
        "Destroy()",
        "offsetof(BlendGroup, layerCount) == 0x00",
        "offsetof(BlendGroup, layerTable) == 0x04",
        "offsetof(BlendGroup, layerRows) == 0x08",
        "offsetof(BlendGroup, activeLayers) == 0x84",
        "sizeof(BlendGroup) == 0xa4",
        "offsetof(TerrainTemplate, width) == 0x00)",
        "offsetof(TerrainTemplate, height) == 0x04)",
        "offsetof(TerrainTemplate, pixelDataSize) == 0x10)",
        "offsetof(TerrainTemplate, firstTable) == 0x14)",
        "offsetof(TerrainTemplate, secondTable) == 0x18)",
        "sizeof(TerrainTemplate) == 0x1c)",
        "offsetof(DynamicSlp, format) == 0x00)",
        "offsetof(DynamicSlp, allocationSize) == 0x04)",
        "offsetof(DynamicSlp, frameArray) == 0x08)",
        "offsetof(DynamicSlp, allocation) == 0x0c)",
        "offsetof(DynamicSlp, frameTable) == 0x10)",
        "offsetof(RenderManager, vtablePointer) == 0x000)",
        "offsetof(RenderManager, renderSupportObject) == 0x110)",
        "offsetof(RenderManager, stockGdiObject) == 0x15c)",
        "offsetof(RenderManager, createdPen) == 0x160)",
        "offsetof(RenderManager, resource0164) == 0x164)",
        "offsetof(RenderManager, waterAnimationSlp) == 0x168)",
        "offsetof(RenderManager, left) == 0x0C)",
        "offsetof(RenderManager, top) == 0x10)",
        "offsetof(RenderManager, width) == 0x14)",
        "offsetof(RenderManager, height) == 0x18)",
        "offsetof(RenderManager, sharedBaseName) == 0x1C)",

        "GetSharedBaseName() const",
        "SharedBaseDeletingDestroyCallback(std::uint32_t flags) const",
        "SharedBaseActivationCallback(std::uint32_t state) const",
        "SharedBaseNotificationCallback(std::uint32_t argument) const",
        "SelectObjectByName(const char16_t *name, void *postSelection)",
        "SelectObject(SharedBaseObject *object, void *postSelection)",
        "RefreshObjectSelection()",
        "DeleteObjectByName(const char16_t *name)",
        "offsetof(SharedBaseObject, field004) == 0x04)",
        "offsetof(SharedBaseObject, field008) == 0x08)",
        "offsetof(RenderOwnedObject, primaryArray) == 0x00)",
        "offsetof(RenderOwnedObject, secondaryArray) == 0x04)",
        "offsetof(RenderOwnedObject, elementCount) == 0x08)",
        "offsetof(RenderOwnedObject, allocatedArrays03C) == 0x3C)",
        "sizeof(RenderOwnedObject) == 0x68)",
        "offsetof(RenderManager, ownedObject018c) == 0x18c)",
        "offsetof(RenderManager, ownedObject0190) == 0x190)",
        "offsetof(RenderManager, ownedObject0194) == 0x194)",
        "offsetof(RenderManager, tileEdgeData) == 0x198)",
        "offsetof(RenderManager, blockEdgeData) == 0x19c)",
        "offsetof(RenderManager, release02dc) == 0x2dc)",
        "offsetof(RenderManager, release02f0) == 0x2f0)",
        "offsetof(RenderManager, allocatedArrays310) == 0x310)",
        "offsetof(RenderManager, fullMapMode) == 0x338)",
        "offsetof(RenderManager, fullMapSurface) == 0x33c)",
        "offsetof(RenderManager, dimensions) == 0x340)",
        "offsetof(RenderManager, terrainSurface) == 0x344)",
        "offsetof(RenderManager, release034c) == 0x34c)",
        "offsetof(RenderManager, terrainLayerPrimary) == 0x354)",
        "offsetof(RenderManager, terrainLayerSecondary) == 0x358)",
        "offsetof(RenderManager, nodeChain374) == 0x374)",
        "offsetof(RenderManager, release378) == 0x378)",
        "Destroy()",
        "DeletingDestroy(std::uint32_t flags)",
        "DrainAndClearNodeChain()",
        "offsetof(DynamicSlp, isValid) == 0x14)",
        "offsetof(DynamicSlp, frameCount) == 0x18)",
        "sizeof(DynamicSlp) == 0x1c)",
        "sizeof(DynamicSlpFrame) == 0x14)",
        "offsetof(DynamicSlpFrame, resource00c) == 0x0c)",
        "offsetof(DynamicSlpFrame, resource010) == 0x10)",
        "DestroyFrameAt",
        "Destroy()",
        "offsetof(RenderManager, renderSupportObject) == 0x110)",
        "offsetof(RenderManager, tileEdgeData) == 0x198)",
        "offsetof(RenderManager, blockEdgeData) == 0x19c)",
        "offsetof(RenderManager, edgeTransitionTable) == 0x1b4)",
        "offsetof(RenderManager, viewIcmMaps) == 0x384",
        "offsetof(RenderManager, terrainTemplates) == 0x3ac",
        "offsetof(RenderManager, filterMapBlocks) == 0x3f0)",
        "offsetof(RenderManager, loqMapBlocks) == 0x434",
        "offsetof(RenderManager, lightMapBlocks) == 0x478)",
        "offsetof(RenderManager, patternMaskBlocks) == 0x4c0)",
        "offsetof(RenderManager, blendGroups) == 0x560)",
        "offsetof(RenderManager, blendCoordinates) == 0xb24)",
        "offsetof(RenderManager, blendMaskTable) == 0xbe8)",
        "offsetof(RenderManager, blendCombinationTable) == 0xbec)",
        "offsetof(RenderManager, renderAssetObject) == 0xbf0)",
        "blendMaskTable",
        "blendCombinationTable",
        "renderAssetObject",
        "blendGroups",
        "blendCoordinates",
        "layerCount",
        "layerTable",
        "layerRows",
        "activeLayers",
        "width",
        "height",
        "fullMapMode",
        "terrainLayerPrimary",
        "terrainLayerSecondary",
        "ReleaseRenderData",
        "LoadEdgeData",
        "LoadRenderData",
    ):
        assert token in header, token

    for token in (
        "GameWorldReferenceObject",
        "GameWorldNamedScreenObject",
        "GameWorld",
        "offsetof(GameWorldReferenceObject, field1070) == 0x1070)",
        "offsetof(GameWorldReferenceObject, field1074) == 0x1074)",
        "offsetof(GameWorldNamedScreenObject, sharedBase) == 0x0000)",
        "offsetof(GameWorldNamedScreenObject, field90c) == 0x090C)",
        "offsetof(GameWorldNamedScreenObject, field910) == 0x0910)",
        "offsetof(GameWorld, mode1e0) == 0x1e0)",
        "offsetof(GameWorld, reference1820) == 0x1820)",
        "offsetof(GameWorld, subStructure1b34) == 0x1b34)",
        "Accessor0043E320()",
        "Accessor0043E370()",
        "SubObject0043E3C0()",
    ):
        assert token in core_header, token

    for token in (
        "OneButtonTechTreeScreenObject",
        "OneButtonTechTreeScreen",
        "TechnologyTreeEntry",
        "TechnologyTreeCatalog",
        "TechnologyTreeQueryObject",
        "TechnologyTreeStateObject",
        "offsetof(TechnologyTreeEntry, match000) == 0x00)",
        "offsetof(TechnologyTreeEntry, match008) == 0x08)",
        "offsetof(TechnologyTreeEntry, match009) == 0x09)",
        "offsetof(TechnologyTreeEntry, match00A) == 0x0A)",
        "sizeof(TechnologyTreeEntry) == 0x0C)",
        "offsetof(TechnologyTreeCatalog, groupCount) == 0x08)",
        "offsetof(TechnologyTreeCatalog, groups00C) == 0x0C)",
        "offsetof(TechnologyTreeCatalog, groupCounts010) == 0x10)",
        "sizeof(TechnologyTreeCatalog) == 0x14)",
        "offsetof(TechnologyTreeQueryObject, state1E3C) == 0x1E3C)",
        "sizeof(TechnologyTreeQueryObject) == 0x1E40)",
        "offsetof(TechnologyTreeStateObject, vtablePointer) == 0x00)",
        "offsetof(TechnologyTreeStateObject, query1B8) == 0x1B8)",
        "offsetof(TechnologyTreeStateObject, field9B1) == 0x9B1)",
        "offsetof(TechnologyTreeStateObject, field9B2) == 0x9B2)",
        "offsetof(TechnologyTreeStateObject, fieldB44) == 0xB44)",
        "offsetof(TechnologyTreeStateObject, fieldB48) == 0xB48)",
        "offsetof(TechnologyTreeStateObject, catalog12AC) == 0x12AC)",
        "offsetof(TechnologyTreeStateObject, lookupOwner424) == 0x424)",
        "offsetof(TechnologyTreeStateObject, mode1E0) == 0x1E0)",
        "FindEntry(",
        "IsState4()",
        "GetField9B1()",
        "GetField9B2()",
        "RefreshIfAllowed(std::uint8_t force)",
        "UpdateFieldB44(std::int32_t previousValue, std::int32_t value)",
        "InvokeCallbackSlot18()",
        "StateCallback()",
        "HandleCommand(",
        "offsetof(OneButtonTechTreeScreen, screenObject) == 0x80C)",
        "CommandCallback(std::uint32_t command, std::uint32_t argument) const",
        "DispatchCommand(std::uint32_t command, std::uint32_t argument)",
        "DispatchCommandFallback(",
    ):
        assert token in ui_header, token

    for token in (
        "HostOptions",
        "GameSessionObject",
        "padding000[0x04]",
        "optionsData",
        "padding008[0x1C - 0x08]",
        "broadcastTarget",
        "padding020[0x1E34 - 0x20]",
        "needsBroadcast",
        "padding1E35[0x2014 - 0x1E35]",
        "optionsDataSize",
        "SetOptions(const void *options, std::uint32_t size)",
        "Clear()",
        "offsetof(HostOptions, optionsData) == 0x04)",
        "offsetof(HostOptions, broadcastTarget) == 0x1C)",
        "offsetof(HostOptions, needsBroadcast) == 0x1E34)",
        "offsetof(HostOptions, optionsDataSize) == 0x2014)",
        "sizeof(HostOptions) >= 0x2018",
        "windowHandle",
        "hostOptions",
        "performanceText",
        "sampleCount",
        "frameCount",
        "totalTime",
        "updateTime",
        "renderTime",
        "screenTime",
        "otherTime",
        "viewTime",
        "mapTime",
        "soundTime",
        "miscellaneousTime",
        "optionsBuffer",
        "FormatPerformanceText()",
        "SetWindowText()",
        "SubmitHostOptions()",
        "offsetof(GameSessionObject, windowHandle) == 0x2C)",
        "offsetof(GameSessionObject, hostOptions) == 0x1B8)",
        "offsetof(GameSessionObject, performanceText) == 0x438)",
        "offsetof(GameSessionObject, sampleCount) == 0x538)",
        "offsetof(GameSessionObject, frameCount) == 0x550)",
        "offsetof(GameSessionObject, totalTime) == 0x560)",
        "offsetof(GameSessionObject, updateTime) == 0x580)",
        "offsetof(GameSessionObject, renderTime) == 0x5A0)",
        "offsetof(GameSessionObject, screenTime) == 0x5C0)",
        "offsetof(GameSessionObject, otherTime) == 0x5E0)",
        "offsetof(GameSessionObject, viewTime) == 0x620)",
        "offsetof(GameSessionObject, mapTime) == 0x640)",
        "offsetof(GameSessionObject, soundTime) == 0x6A0)",
        "offsetof(GameSessionObject, miscellaneousTime) == 0x700)",
        "offsetof(GameSessionObject, optionsBuffer) == 0x92C)",
        "sizeof(GameSessionObject) >= 0x9DC",
    ):
        assert token in performance_header, token

    behavior_test_path = render_root / "pc_render_test.cpp"
    assert behavior_test_path.is_file()
    behavior_test = behavior_test_path.read_text(encoding="utf-8")
    for token in (
        "0x208",
        "0x12345678",
        "0x1024",
        "0x0768",
        "0x424",
        "0x212",
        "0x149",
        "0x17",
        "0x1e",
        "0x400",
        "0x7c",
        "manager.width = 0x80",
        "manager.height = 0x50",
        '"Full Map Buffer"',
        "SetFullMapMode",
        "GetActiveRenderTarget",
        "BuildBlendTables",
        "EnsureTerrainBuffer",
        "ReleaseFullMapBuffer",
        "ReleaseTerrainBuffer",
        "ReleaseMemory_006139B4",
        "releasedPointers",
        "primaryElements",
        "nullPrimaryLayer",
        "expectedNullPrimaryReleases",
        "primarySecondaryElements",
        "primaryAuxiliary058",
        "primaryAuxiliary05C",
        "primaryAuxiliary060",
        "primaryAuxiliary06C",
        "secondaryElements",
        "secondarySecondaryElements",
        "secondaryAuxiliary058",
        "secondaryAuxiliary05C",
        "secondaryAuxiliary060",
        "secondaryAuxiliary06C",
        "elementCount = 2",
        "elementCount = -1",
        "expectedPrimaryReleases",
        "expectedSecondaryReleases",
        "tracking.releasedPointers.size() != 18",
    ):
        assert token in behavior_test, token

    loader_test_path = render_root / "pc_loader_test.cpp"
    assert loader_test_path.is_file()
    loader_test = loader_test_path.read_text(encoding="utf-8")
    for token in (
        "TempDataDirectory",
        '"DATA\\\\VIEW_ICM.DAT"',
        '"DATA\\\\STEMPLET.DAT"',
        '"DATA\\\\FilterMaps.dat"',
        '"DATA\\\\LightMaps.dat"',
        '"DATA\\\\PatternMasks.dat"',
        '"DATA\\\\blendomatic.dat"',
        '"DATA\\\\LoqMaps.dat"',
        "MakeBlendData",
        "0xDEADBEEF",
        "0x12345678",
        "0x8000",
        "0x84",
        "0xBE8",
        "0xBEC",
        "LoadRenderData",
        "RenderDataLoadedFlag_00683CC0",
        "RenderDataTablePointer_00683C80",
    ):
        assert token in loader_test, token

    edge_test_path = render_root / "pc_edge_loader_test.cpp"
    assert edge_test_path.is_file()
    edge_test = edge_test_path.read_text(encoding="utf-8")
    for token in (
        "RunSyntheticTest",
        "RunRetailTest",
        '"DATA\\\\TILEEDGE.DAT"',
        '"DATA\\\\BLKEDGE.DAT"',
        "MakeTileEdgeData",
        "MakeBlockEdgeData",
        "ExpectedEdgeTransitions",
        "0x110",
        "0x198",
        "0x19C",
        "0x1B4",
        "47",
        "kTilePairCount",
        "kBlockEntryCount",
        "0xFF",
        "128",
        "LoadEdgeData",
    ):
        assert token in edge_test, token

    dynamic_slp_test_path = render_root / "pc_dynamic_slp_test.cpp"
    assert dynamic_slp_test_path.is_file()
    dynamic_slp_test = dynamic_slp_test_path.read_text(encoding="utf-8")
    for token in (
        "VerifyLayoutContracts",
        "ConstructFromTerrainTemplate",
        "AllocateMemory_006146C3",
        "0x322e304eu",
        '"Dynamically GeneratedSLP"',
        "0x40",
        "0x20",
        "kPixelDataSize",
        "kFirstTableSize",
        "kSecondTableOffset",
        "kAllocationSize",
        "firstTable",
        "secondTable",
        "pixelAreaIsUninitialized",
    ):
        assert token in dynamic_slp_test, token

    dynamic_slp_destructor_test_path = (
        render_root / "pc_dynamic_slp_destructor_test.cpp"
    )
    assert dynamic_slp_destructor_test_path.is_file()
    dynamic_slp_destructor_test = dynamic_slp_destructor_test_path.read_text(
        encoding="utf-8"
    )
    for token in (
        "DynamicSlpFrame",
        "Destroy()",
        "ReleaseMemory_006139B4",
        "DecommitVirtualMemory_00543950",
        "FreeMemory_006137BE",
        "format = 1",
        "format = 0",
        "frameCount = 2",
        "frameCount = 0",
        "frameCount = -1",
        "resource00c",
        "resource010",
    ):
        assert token in dynamic_slp_destructor_test, token

    render_manager_destroy_test_path = (
        render_root / "pc_render_manager_destroy_test.cpp"
    )
    assert render_manager_destroy_test_path.is_file()
    render_manager_destroy_test = render_manager_destroy_test_path.read_text(
        encoding="utf-8"
    )
    for token in (
        "EventKind::Release",
        "EventKind::Decommit",
        "EventKind::Free",
        "EventKind::DeleteObject",
        "EventKind::SurfaceDestroy",
        "EventKind::CleanupRenderSupport",
        "EventKind::LinkedObjectNotify",
        "Import_DeleteObject_00635034",
        "Import_VirtualFree_006350E8",
        "GlobalStateObject",
        "kDirectSetter144Value",
        "kDirectSetter148Value",
        "kInitialGlobalState144",
        "kInitialGlobalState148",
        "release034cOrderProbe",
        "release378OrderProbe",
        "pre-setter value at +0x34C release",
        "cleared before +0x378 release",
        "std::u16string sharedBaseNameStorage",
        "SharedBaseRegistry registry{}",
        "SharedBaseObject forgottenObject{}",
        "SharedBaseObject retainedObject{}",
        "SharedBaseObject duplicateObject{}",
        "SharedBaseRegistryNode registryFirstNode{}",
        "SharedBaseRegistryNode registrySecondNode{}",
        "SharedBaseRegistryNode registryThirdNode{}",
        "SharedBaseRegistryNode sentinelNode{}",
        "registry.nodeCount018 = 3",
        "duplicateObject.sharedBaseName = firstName.c_str()",
        "registry.FindNodeByName(nullptr)",
        "registry.FindNodeByName(firstName.c_str())",
        "registry.FindNodeByName(lowCodeUnitName.c_str())",
        "registry.FindNodeByName(differentHighCodeUnitName.c_str())",
        "low byte equals zero but the high code unit differs",
        "registry.ClearReferencesToObject(&forgottenObject)",
        "registry.ClearReferencesToObject(nullptr)",
        "forgotten reference at +0x04 is cleared",
        "null argument retains reference at +0x08",
        "null argument retains reference at +0x0C",
        "null argument retains reference at +0x10",
        "retained reference at +0x08 is preserved",
        "registry sentinel and count are preserved",
        "u\"shared-base-name\"",
        "std::u16string(manager.GetSharedBaseName())",
        "sharedBaseNameStorage.c_str()",
        "GetSharedBaseName()",
        "RenderOwnedObject pointerReleaseProbe{}",
        "pointerReleaseProbe.ReleasePointerList()",
        "aoe2::pc::RenderOwnedObject ownedObject018c{}",
        "aoe2::pc::RenderOwnedObject ownedObject0190{}",
        "aoe2::pc::RenderOwnedObject ownedObject0194{}",
        "aoe2::pc::TerrainLayer terrainLayerPrimary{}",
        "aoe2::pc::TerrainLayer terrainLayerSecondary{}",
        "pointerReleasePrimary",
        "pointerReleaseSecondary",
        "ownedObject018cAllocations",
        "ownedObject0190Allocations",
        "ownedObject0194Allocations",
        "primaryElements",
        "primarySecondaryElements",
        "primaryAuxiliary058",
        "primaryAuxiliary05C",
        "primaryAuxiliary060",
        "primaryAuxiliary06C",
        "secondaryElements",
        "secondarySecondaryElements",
        "secondaryAuxiliary058",
        "secondaryAuxiliary05C",
        "secondaryAuxiliary060",
        "secondaryAuxiliary06C",
        "elementCount = 2",
        "elementCount = -1",
        "primary terrain layer array at +0x00 is retained",
        "primary terrain layer array at +0x04 is retained",
        "secondary terrain layer array at +0x00 is retained",
        "secondary terrain layer array at +0x04 is retained",
        "{EventKind::Release, primaryElements}",
        "{EventKind::Release, secondaryElements}",
        "{EventKind::Free, &terrainLayerPrimary}",
        "{EventKind::Free, &terrainLayerSecondary}",
        "globalState.stateField144 == 0",
        "globalState.stateField148 == 0",
        "RenderManagerLinkedNode",
        "firstNode.next",
        "secondNode.next",
        "thirdNode.next",
        "{EventKind::Release, &thirdNode}",
        "node-chain head is cleared by 0x00421D00",
        "flagsZeroManager.sharedBaseName = sharedBaseNameStorage.c_str();",
        "waterAnimationSlp",
        "renderAssetSlp",
        "reinterpret_cast<void *>(0x00642a90)",
        "DeletingDestroy(0)",
        "flagsOneManager.sharedBaseName = sharedBaseNameStorage.c_str();",
        "DeletingDestroy(1)",
        "is retained",
    ):
        assert token in render_manager_destroy_test, token

    game_world_test_path = core_root / "pc_game_world_accessors_test.cpp"
    assert game_world_test_path.is_file()
    game_world_test = game_world_test_path.read_text(encoding="utf-8")
    for token in (
        "0x005601E0",
        "0x0043E320",
        "0x0043E370",
        "0x0043E3C0",
        "registry.FindObjectByName",
        "GameWorldNamedScreenObject",
        "GameWorldReferenceObject",
        "SharedBaseRegistry_007861B8",
        "ScenarioEditorScreen_0066F050",
        "namedScreenObject.sharedBase.sharedBaseName",
        "LinkRegistry(",
        "for (std::uint32_t mode = 0; mode <= 9; ++mode)",
        "world.Accessor0043E320() == &referenceField1070Storage",
        "world.Accessor0043E370() == &referenceField1074Storage",
        "world.Accessor0043E320() == &namedField90cStorage",
        "world.Accessor0043E370() == &namedField910Storage",
        "world.reference1820 = nullptr",
        "LinkRegistry(SharedBaseRegistry_007861B8, emptySentinel, emptyNode, nullptr)",
        "world.SubObject0043E3C0() == world.subStructure1b34",
    ):
        assert token in game_world_test, token

    transition_test_path = (
        render_root / "pc_shared_base_registry_transition_test.cpp"
    )
    assert transition_test_path.is_file()
    transition_test = transition_test_path.read_text(encoding="utf-8")
    for token in (
        "0x00560320",
        "0x00560490",
        "0x00560510",
        "0x005606B0",
        "using aoe2::pc::SharedBaseObject;",
        "using aoe2::pc::SharedBaseRegistry;",
        "using aoe2::pc::SharedBaseRegistryNode;",
        "EventKind::Activation",
        "EventKind::Notification",
        "EventKind::UpdateWindow",
        "EventKind::DeletingDestroy",
        "EventKind::ReleaseNode",
        "StoreCallback",
        "static_assert(sizeof(Callback) >= sizeof(void *));",
        "alignas(Callback) unsigned char callbackStorage[sizeof(Callback)] = {};",
        "std::memcpy(&vtableEntry, callbackStorage, sizeof(vtableEntry));",
        "kTestWindowHandle",
        "WindowHandle_007911D8 = kTestWindowHandle;",
        "WindowHandle_007911D8",
        "Import_UpdateWindow_006352B4",
        "Import_ReleaseCapture_0063539C",
        "SharedBaseObject::SharedBaseDeletingDestroyCallback",
        "SharedBaseObject::SharedBaseActivationCallback",
        "SharedBaseObject::SharedBaseNotificationCallback",
        'u"valid-miss-name"',
        'SelectObjectByName(u"missing", postSelectionStorage) == 0',
        'SelectObjectByName(u"candidate-screen", postSelectionStorage) == 1',
        "retainedCurrent.capturedInput068 == nullptr",
        "releaseCaptureCallCount == 1",
        "registry.reference008 == nullptr",
        "candidate.field004 == &oldObject",
        "candidate.field008 == nullptr",
        "registry.reference010 == &candidate",
        "registry.reference00C == &candidate",
        "EventKind::Activation",
        "EventKind::Notification",
        "EventKind::UpdateWindow",
        "registry.reference010 = nullptr;",
        'SelectObjectByName(u"candidate-screen", nullptr) == 1',
        "candidate.field004 == nullptr",
        "registry.reference00C == nullptr",
        "registry.RefreshObjectSelection();",
        "candidate.field008 == &deletionObject",
        'DeleteObjectByName(nullptr) == 0',
        'DeleteObjectByName(u"missing") == 0',
        'DeleteObjectByName(u"deletion-screen") == 1',
        "sentinel.next == &candidateNode",
        "candidateNode.previous == &sentinel",
        "EventKind::DeletingDestroy",
        "EventKind::ReleaseNode",
    ):
        assert token in transition_test, token

    one_button_tech_tree_test_path = (
        ui_root / "pc_one_button_tech_tree_command_test.cpp"
    )
    assert one_button_tech_tree_test_path.is_file()
    one_button_tech_tree_test = one_button_tech_tree_test_path.read_text(
        encoding="utf-8"
    )
    for token in (
        "0x005AF0C0",
        "0x0051DCB0",
        "0x17D3",
        "0x0066F310",
        "using aoe2::pc::OneButtonTechTreeScreen;",
        "using aoe2::pc::OneButtonTechTreeScreenObject;",
        "EventKind::Capture",
        "EventKind::Activation",
        "EventKind::Notification",
        "EventKind::UpdateWindow",
        "EventKind::DeletingDestroy",
        "EventKind::ReleaseNode",
        "EventKind::Command",
        "StoreCallback",
        "static_assert(sizeof(Callback) >= sizeof(void *));",
        "alignas(Callback) unsigned char callbackStorage[sizeof(Callback)] = {};",
        "std::memcpy(&vtableEntry, callbackStorage, sizeof(vtableEntry));",
        "WindowHandle_007911D8",
        "WindowHandle_007911D8 = kTestWindowHandle;",
        "Import_UpdateWindow_006352B4",
        "Import_ReleaseCapture_0063539C",
        "OneButtonTechTreeScreenObject::CommandCallback",
        'u"active-tech-tree"',
        'u"One Button Tech Tree Screen"',
        "owner.DispatchCommand(kSpecialCommand, kArgument)",
        "oldCurrent.capturedInput068 == nullptr",
        "releaseCaptureCallCount == 1",
        "screen.field004 == &oldSelected",
        "SharedBaseRegistry_007861B8.reference010 == &screen",
        "SharedBaseRegistry_007861B8.reference008 == nullptr",
        "SharedBaseRegistry_007861B8.reference00C == nullptr",
        "SharedBaseRegistry_007861B8.nodeCount018 == 1",
        "sentinel.next == &screenNode",
        "screenNode.next == &sentinel",
        "CheckEvent(4, EventKind::UpdateWindow, kTestWindowHandle",
        "CheckEvent(5, EventKind::DeletingDestroy, &oneButton, 1",
        "CheckEvent(6, EventKind::ReleaseNode, &oneButtonNode",
        "CheckEvent(7, EventKind::Command, &screen, kSpecialCommand, kArgument",
        "commandCallbackResult = 0;",
        "owner.DispatchCommand(0x1234, 0x8765)",
        "events.size() == 1",
        "owner.screenObject = nullptr;",
        "owner.DispatchCommand(0x9999, 0x4321)",
        "events.empty()",
        "owner.DispatchCommandFallback(0xABCD, 0xEF01)",
    ):
        assert token in one_button_tech_tree_test, token

    one_button_tech_tree_state_test_path = (
        ui_root / "pc_one_button_tech_tree_state_test.cpp"
    )
    assert one_button_tech_tree_state_test_path.is_file()
    one_button_tech_tree_state_test = (
        one_button_tech_tree_state_test_path.read_text(encoding="utf-8")
    )
    for token in (
        "0x00447950",
        "0x0058F550",
        "0x005D92E0",
        "0x005EAE80",
        "0x005EAE90",
        "0x005E7380",
        "0x005E7450",
        "0x005B1960",
        "using aoe2::pc::TechnologyTreeCatalog;",
        "using aoe2::pc::TechnologyTreeEntry;",
        "using aoe2::pc::TechnologyTreeQueryObject;",
        "using aoe2::pc::TechnologyTreeStateObject;",
        "EventKind::StateCallback",
        "EventKind::Capture",
        "EventKind::Activation",
        "EventKind::Notification",
        "EventKind::UpdateWindow",
        "EventKind::DeletingDestroy",
        "EventKind::ReleaseNode",
        "TechnologyTreeStateObject::StateCallback",
        "StoreCallback",
        "static_assert(sizeof(Callback) >= sizeof(void *));",
        "alignas(Callback) unsigned char callbackStorage[sizeof(Callback)] = {};",
        "FindEntry(-1, 0, 0, 0, 0) == -1",
        "FindEntry(2, 0, 0, 0, 0) == -1",
        "FindEntry(1, 0, 0, 0, 0) == -1",
        "FindEntry(0, 0x22222222, 0x23, 0x34, 0x45) == 1",
        "FindEntry(0, 0x11111111, 0x21, 0x33, 0x44) == -1",
        "IsState4() == 1",
        "IsState4() == 0",
        "GetField9B1() == 0xA1",
        "GetField9B2() == 0xA2",
        "RefreshIfAllowed(1) == 0",
        "RefreshIfAllowed(0) == 0",
        "RefreshIfAllowed(0) == 1",
        "UpdateFieldB44(1, 0x999)",
        "UpdateFieldB44(0, 0xAAA)",
        "UpdateFieldB44(0x123, 0xBBB)",
        "state.fieldB44 == 1",
        "state.fieldB48 == 0x888",
        "state.fieldB48 == 0",
        "state.fieldB48 == 0xBBB",
        "EventKind::StateCallback, &state",
        "constexpr std::uint32_t kMatchingCommand = 0x001C;",
        "constexpr std::uint32_t kUnusedArgument = 0xDEADBEEF;",
        "constexpr std::uint32_t kMatch00C = 0xAA;",
        "constexpr std::uint32_t kMatch010 = 0xBB;",
        "constexpr std::uint32_t kMatch014 = 0xCC;",
        "constexpr std::int32_t kCategory = 0x2B;",
        "TechnologyTreeEntry entries[0x2C]",
        "state.mode1E0 = 0",
        "state.field9B1 = 1",
        "state.field9B2 = 1",
        "state.fieldB44 = 0",
        "owner.HandleCommand(",
        "result == 0",
        "state.fieldB44 == 1",
        "state.fieldB48 == 0",
        "oldCurrent.capturedInput068 == nullptr",
        "releaseCaptureCallCount == 1",
        "screen.field004 == &oldCurrent",
        "SharedBaseRegistry_007861B8.reference010 == &screen",
        "SharedBaseRegistry_007861B8.nodeCount018 == 1",
        "events.size() == 8",
        "CheckEvent(0, EventKind::StateCallback, &state",
        "CheckEvent(1, EventKind::Capture",
        "CheckEvent(2, EventKind::Activation, &oldCurrent, 0",
        "CheckEvent(3, EventKind::Activation, &screen, 1",
        "CheckEvent(4, EventKind::Notification, &screen, 2",
        "CheckEvent(5, EventKind::UpdateWindow,",
        "CheckEvent(6, EventKind::DeletingDestroy, &technologyTree, 1",
        "CheckEvent(7, EventKind::ReleaseNode, &technologyTreeNode",
        "commandBranchResult == 0",
        "state.fieldB44 == 1",
        "entries[kCategory].match000 == static_cast<std::int32_t>(kMatchingCommand)",
        "noOpResult == 0",
        "state.fieldB44 == 0x1357",
        "state.fieldB48 == 0x2468",
        "events.empty()",
    ):
        assert token in one_button_tech_tree_state_test, token

    performance_test_path = (
        performance_root / "pc_game_session_performance_test.cpp"
    )
    assert performance_test_path.is_file()
    performance_test = performance_test_path.read_text(encoding="utf-8")
    for token in (
        "0x005DBBB0",
        "0x005DBC60",
        "0x005E8F70",
        "0x005E9000",
        "0x005E9020",
        "using aoe2::pc::GameSessionObject;",
        "using aoe2::pc::HostOptions;",
        "SetWindowTextCall",
        "FreeCall",
        "nextAllocation",
        "Import_SetWindowTextA_006352C8",
        "originalData[0xAF] = 0x34;",
        "allocationData[0xB0] = 0xA5",
        "options.SetOptions(originalData, sizeof(originalData)) == 1",
        "allocationSizes.at(0) == 0xB1",
        "freeCalls.at(0).pointer == originalData",
        "options.optionsDataSize == 0xB0",
        "static_cast<std::uint8_t *>(options.optionsData)[0xB0] == 0xA5",
        "options.needsBroadcast == 1",
        "noBroadcast.SetOptions(originalData, sizeof(originalData)) == 1",
        "noBroadcast.needsBroadcast == 0",
        "noBroadcast.SetOptions(nullptr, 0) == 1",
        "allocationSizes.size() == 1",
        "options.SetOptions(nullptr, 0xB0) == 1",
        "freeCalls.size() == 2",
        "options.optionsData == nullptr",
        "options.optionsDataSize == 0",
        "options.needsBroadcast == 1",
        "options.Clear()",
        "options.optionsDataSize == 0x123",
        "options.SetOptions(originalData, 0x7D1) == 0",
        "allocationSizes.empty()",
        "freeCalls.empty()",
        "options.optionsData == allocationData",
        "options.optionsDataSize == 0xB0",
        "options.needsBroadcast == 0",
        "options.SetOptions(originalData, 0xB0) == 0",
        "allocationSizes.size() == 1",
        "freeCalls.size() == 1",
        "freeCalls.at(0).pointer == originalData",
        "options.optionsData == nullptr",
        "options.optionsDataSize == 0",
        "options.needsBroadcast == 0",
        "extreme.sampleCount = 1",
        "std::numeric_limits<std::uint32_t>::max()",
        "extremeWritten == 161",
        "session.sampleCount = 0",
        "setTextResult == 17",
        "setWindowTextCalls.at(0).window == window",
        "setWindowTextCalls.at(0).text == session.performanceText",
        "session.SubmitHostOptions()",
        "submitted == 1",
        "allocationSizes.at(0) == 0xB1",
        "options.optionsDataSize == 0xB0",
        "session.hostOptions = nullptr",
        "nullSinkResult == reinterpret_cast<std::int32_t>(&session)",
        "allocationSizes.empty() && freeCalls.empty()",
    ):
        assert token in performance_test, token

    ai_test_path = ai_root / "pc_ai_object_identity_test.cpp"
    assert ai_test_path.is_file()
    ai_test = ai_test_path.read_text(encoding="utf-8")
    for token in (
        ['0x005F6FA0',
         '0x005F6FD0',
         '0x005F6FF0',
         '0x005F5B90',
         '0x005F5BD0',
         '0x005F5BF0',
         '0x005F5C20',
         '0x005F5D90',
         '0x005F5DC0',
         '0x005F5DE0',
         '0x005F5DF0',
         '0x005F5E20',
         '0x005F5E40',
         '0x005F6100',
         '0x005F61B0',
         '0x005F6160',
         '0x005F6180',
         '0x005F6190',
         '0x005F6250',
         '0x005F62A0',
         '0x005F62B0',
         '0x005F6300',
         '0x005F6310',
         '0x005F63A0',
         '0x00792A3C',
         '0x00680A3C',
         'kMainDecisionModuleTypeId = 0x3E8',
         'kTacticalModuleTypeId = 0x3F1',
         'kTradeModuleTypeId = 0x3F2',
         'kIgnoredConstructorArgument = 0x42424242',
         'kStrategyAIModuleTypeId = 0x3F0',
         'kStrategyAIOwnerId = 0x33',
         'kStrategyAIArgument008 = 0x55667788',
         'kTacticalAIOwnerId = 0x22',
         'kTacticalAIArgument008 = 0x11223344',
         'kTradeAIOwnerId = 0x11',
         'kTradeAIArgument008 = 0xAABBCCDD',
         'kTradeAIAlternateOwnerId = 0x19',
         'kTradeAIUnusedArgument008 = 0x77665544',
         'kTradeAIName[] = "Trade AI"',
         'kDiplomacyAIModuleTypeId = 0x3EB',
         'kDiplomacyAIOwnerId = 0x99',
         'kDiplomacyAIArgument008 = 0x12349ABC',
         'kDiplomacyAIDefaultField = 0x31',
         'kDiplomacyAIAlternateOwnerId = 0xAA',
         'kDiplomacyAIStreamDescriptor = 0x13579BDF',
         'kDiplomacyAIFieldF4Values[10]',
         'kDiplomacyAIField11CValues[10]',
         'kDiplomacyAIField144Values[10]',
         'kDiplomacyAIName[] = "Diplomacy AI"',
         'diplomacy.Construct005FA470(kDiplomacyAIOwnerId, kDiplomacyAIArgument008)',
         'diplomacy.Construct005FA500(kDiplomacyAIAlternateOwnerId, kDiplomacyAIStreamDescriptor)',
         'diplomacy.ScalarDestroy005FA5C0()',
         'diplomacy.DeletingDestroy005FA4E0(0)',
         'diplomacy.DeletingDestroy005FA4E0(1)',
         '0x005FA470 initializes all ten +0xF4-series fields to 0x31',
         '0x005FA470 initializes all ten +0x11C-series fields to 0x31',
         '0x005FA470 initializes all ten +0x144-series bytes to one',
         '0x005FA470 preserves the two reserved bytes at +0x14E',
         '0x005FA470 stores -1 at +0x150',
         '0x005FA500 reads sequential four-byte values into the +0xF4-series fields',
         '0x005FA500 reads sequential four-byte values into the +0x11C-series fields',
         '0x005FA500 reads sequential one-byte values into the +0x144-series fields',
         '0x005FA500 calls the guarded read helper thirty times with one descriptor',
         '0x005FA5C0 clears the field at +0xF0',
         '0x005FA5C0 preserves each +0xF4-series field',
         '0x005FA5C0 preserves each +0x11C-series field',
         '0x005FA5C0 preserves each +0x144-series byte',
         '0x005FA5C0 preserves the two reserved bytes at +0x14E',
         '0x005FA5C0 preserves the field at +0x150',
         '0x005FA4E0 clears +0xF0 through the scalar destructor',
         '0x005FA4E0 closes the stream before freeing the Diplomacy AI component',
         'kEmotionalAIModuleTypeId = 0x3EC',
         'kEmotionalAIOwnerId = 0x66',
         'kEmotionalAIArgument008 = 0x77665544',
         'kEmotionalAIDefaultFieldF4 = 0x31',
         'kEmotionalAIAlternateOwnerId = 0x77',
         'kEmotionalAIStreamDescriptor = 0x5678',
         'kEmotionalAITransferredFieldF4Values[6] = {1, 2, 3, 4, 5, 6}',
         'kEmotionalAIName[] = "Emotional AI"',
         'emotional.Construct005F9FB0(kEmotionalAIOwnerId, kEmotionalAIArgument008)',
         'emotional.Construct005FA110(kEmotionalAIAlternateOwnerId, kEmotionalAIStreamDescriptor)',
         'emotional.ScalarDestroy005FA280()',
         'emotional.DeletingDestroy005FA0F0(0)',
         'emotional.DeletingDestroy005FA0F0(1)',
         '0x005F9FB0 initializes all six +0xF4-series fields to 0x31',
         '0x005FA110 reads sequential four-byte values into the six +0xF4-series fields',
         '0x005FA110 calls the guarded read helper exactly six times with one descriptor',
         '0x005FA280 clears the field at +0xF0',
         '0x005FA280 preserves all six +0xF4-series fields',
         '0x005FA0F0 clears +0xF0 through the scalar destructor',
         '0x005FA0F0 closes the stream before freeing the Emotional AI component',
         'kResourceAIModuleTypeId = 0x3EF',
         'kResourceAIOwnerId = 0x55',
         'kResourceAIFieldF4Value = 0x1C',
         'kResourceAIUnreadArgument00C = 0xAA11BB22',
         'kResourceAIUnreadArgument010 = 0x77',
         'kResourceAIUnreadArgument014 = 0x12345678',
         'kResourceAIUnreadArgument018 = 0x9ABCDEF0',
         'kResourceAIAlternateOwnerId = 0x88',
         'kResourceAIStreamDescriptor = 0x1234',
         'kResourceAITransferredValueF4 = 5',
         'kResourceAIName[] = "Resource AI"',
         'kAbbreviatedResourceAIName[] = "ResAI"',
         'resource.Construct0048A030(kResourceAIOwnerId, kResourceAIFieldF4Value, kResourceAIUnreadArgument00C, kResourceAIUnreadArgument010,',
         'resource.Construct0048A090(kResourceAIAlternateOwnerId, kResourceAIStreamDescriptor)',
         'resource.ScalarDestroy0048A110()',
         'resource.DeletingDestroy0048A070(0)',
         'resource.DeletingDestroy0048A070(1)',
         '0x0048A030 supplies the Resource AI module-type value 0x3EF',
         '0x0048A030 stores its second argument at +0xF4',
         '0x0048A030 does not call the guarded transfer helper',
         '0x0048A090 stores four source bytes at +0xF4',
         '0x0048A090 calls the guarded read helper exactly once',
         '0x0048A110 preserves the field at +0xF0',
         '0x0048A110 preserves the field at +0xF4',
         '0x0048A070 preserves +0xF0 through the scalar destructor',
         '0x0048A070 preserves +0xF4 through the scalar destructor',
         '0x0048A070 closes the stream before freeing the Resource AI component',
         'kConAIModuleTypeId = 0x3EA',
         'kConAIOwnerId = 0x87',
         'kConAIArgument008 = 0x12345678',
         'kConAIAlternateOwnerId = 0xAC',
         'kConAIStreamDescriptor = 0x2468ACE0',
         'kConAIListOneValues[13]',
         'kConAIListTwoValues[13]',
         'kConAIName[] = "ConAI"',
         'conai.Construct005FADA0(kConAIOwnerId, kConAIArgument008)',
         'alternateConAI.Construct005FAEC0(kConAIAlternateOwnerId, kConAIStreamDescriptor)',
         'CountEvents("read-guarded") == 54',
         '0x005FAEC0 consumes 54 guarded reads for two first-list items and one second-list item',
         '0x005FAEC0 reads +0x308 and +0x30C and preserves the constructed zero at +0x310',
         '0x005FAEC0 appends the first list so +0x70 walks newest-to-oldest and +0x6C walks oldest-to-newest',
         'firstWrapperIndexes[7] = {3, 4, 5, 6, 7, 8, 0}',
         'secondWrapperIndexes[7] = {3, 4, 5, 6, 7, 8, 0}',
         'conai.ScalarDestroy005FB3D0()',
         'conai.DeletingDestroy005FAEA0(0)',
         'conai.DeletingDestroy005FAEA0(1)',
         '0x005FADA0 clears the field at +0xF0',
         '0x005FADA0 clears the field at +0x174',
         "0x005FADA0 restores the first object's field at +0x6C",
         "0x005FADA0 restores the second object's field at +0x70",
         '0x005FADA0 writes one terminator to the field at +0x1F8',
         '0x005FADA0 stores -1.0f at +0x2FC, +0x300, and +0x304',
         '0x005FB3D0 clears the first list count at +0xF0',
         '0x005FB3D0 clears the second list count at +0x174',
         "0x005FB3D0 resets the first object's fields at +0x6C and +0x70",
         "0x005FB3D0 resets the second object's fields at +0x6C and +0x70",
         '0x005FB3D0 preserves the field at +0x1F8',
         '0x005FB3D0 preserves the float fields at +0x2FC through +0x304',
         '0x005FB3D0 preserves the fields at +0x308 through +0x310',
         '0x005FAEA0 skips the first list when +0xF0 is zero and still destroys the second list',
         'kInfAIModuleTypeId = 0x3ED',
         'kInfAIOwnerId = 0x44',
         'kInfAIArgument008 = 0x1234ABCD',
         'kInfAIName[] = "InfAI"',
         'inf.Construct005F6FA0(kInfAIOwnerId, kInfAIArgument008)',
         'inf.ScalarDestroy005F6FF0()',
         'inf.DeletingDestroy005F6FD0(0)',
         'inf.DeletingDestroy005F6FD0(1)',
         '0x005F6FA0 supplies the InfAI module-type value 0x3ED',
         '0x005F6FA0 stores its first argument as the owner identifier',
         '0x005F6FF0 tail-jumps to the identity scalar destructor',
         '0x005F6FD0 closes the stream before freeing the InfAI component',
         'offsetof(aoe2::pc::TradeAIComponent, fieldF0) == 0x0F0)',
         'sizeof(aoe2::pc::TradeAIComponent) == 0x0F4)',
         'trade.Construct005F5B90(kTradeAIOwnerId, kTradeAIArgument008)',
         'trade.Construct005F5BF0(kTradeAIAlternateOwnerId, kTradeAIUnusedArgument008)',
         'trade.ScalarDestroy005F5C20()',
         'trade.DeletingDestroy005F5BD0(0)',
         'trade.DeletingDestroy005F5BD0(1)',
         '0x005F5B90 supplies the Trade AI module-type value 0x3F2',
         '0x005F5B90 stores its first argument as the owner identifier',
         '0x005F5BF0 never reads its own second stack argument',
         '0x005F5C20 clears the Trade AI component field at +0xF0',
         '0x005F5BD0 closes the stream before freeing the Trade AI component',
         'kTacticalAIName[] = "TacAI"',
         'tactical.Construct005F5D90(kTacticalAIOwnerId, kTacticalAIArgument008)',
         'tactical.ScalarDestroy005F5DE0()',
         'tactical.DeletingDestroy005F5DC0(0)',
         'tactical.DeletingDestroy005F5DC0(1)',
         '0x005F5D90 supplies the Tactical AI module-type value 0x3F1',
         '0x005F5D90 stores its first argument as the owner identifier',
         '0x005F5DE0 tail-jumps to the identity scalar destructor',
         '0x005F5DC0 closes the stream before freeing the Tactical AI component',
         'kStrategyAIName[] = "Strategy AI"',
         'strategy.Construct005F5DF0(kStrategyAIOwnerId, kStrategyAIArgument008)',
         'strategy.ScalarDestroy005F5E40()',
         'strategy.DeletingDestroy005F5E20(0)',
         'strategy.DeletingDestroy005F5E20(1)',
         '0x005F5DF0 supplies the Strategy AI module-type value 0x3F0',
         '0x005F5DF0 stores its first argument as the owner identifier',
         '0x005F5E40 tail-jumps to the identity scalar destructor',
         '0x005F5E20 closes the stream before freeing the Strategy AI component',
         'offsetof(aoe2::pc::AIObjectEmbedded, vtablePointer) == 0x000)',
         'offsetof(aoe2::pc::AIObjectEmbedded, moduleTypeId) == 0x004)',
         'offsetof(aoe2::pc::AIObjectEmbedded, name) == 0x008)',
         'sizeof(aoe2::pc::AIObjectEmbedded::name) == 0x40)',
         'sizeof(aoe2::pc::AIObjectEmbedded) == 0x048)',
         'offsetof(aoe2::pc::AIObjectIdentity, baseObject) == 0x004)',
         'offsetof(aoe2::pc::AIObjectIdentity, ownerId) == 0x04C)',
         'offsetof(aoe2::pc::AIObjectIdentity, ownerName) == 0x050)',
         'sizeof(aoe2::pc::AIObjectIdentity::ownerName) == 0x040)',
         'offsetof(aoe2::pc::AIObjectIdentity, field90) == 0x090)',
         'offsetof(aoe2::pc::AIObjectIdentity, field94) == 0x094)',
         'offsetof(aoe2::pc::AIObjectIdentity, field98) == 0x098)',
         'offsetof(aoe2::pc::AIObjectIdentity, historyLoggingEnabled) == 0x09C)',
         'offsetof(aoe2::pc::AIObjectIdentity, fieldA0) == 0x0A0)',
         'offsetof(aoe2::pc::AIObjectIdentity, fieldA4) == 0x0A4)',
         'offsetof(aoe2::pc::AIObjectIdentity, fieldE4) == 0x0E4)',
         'offsetof(aoe2::pc::AIObjectIdentity, fieldE8) == 0x0E8)',
         'offsetof(aoe2::pc::AIObjectIdentity, fieldEC) == 0x0EC)',
         'sizeof(aoe2::pc::AIObjectIdentity) == 0x0F0)',
         'embedded.Construct005F6100("Tactical AI", kTacticalModuleTypeId)',
         'embedded.Construct005F6100(nullptr, kTradeModuleTypeId)',
         'object.Construct005F61B0(kBaseName, kMainDecisionModuleTypeId, kOwnerId, kIgnoredConstructorArgument)',
         '0x005F6100 stores the module-type value at embedded +0x04',
         '0x005F6100 leaves the final embedded-name byte at +0x4B unchanged',
         '0x005F6100 writes one terminator for a null name',
         '0x005F6100 does not call the bounded copier for a null name',
         '0x005F61B0 stores the third argument at +0x4C',
         '0x005F61B0 copies the retail Unknown string into +0x50',
         '0x005F61B0 leaves the remainder of the 0x40-byte owner-name region unchanged',
         '0x005F61B0 clears +0x90',
         '0x005F61B0 clears +0x94',
         '0x005F61B0 clears +0x98',
         '0x005F61B0 clears +0x9C',
         '0x005F61B0 clears +0xA0',
         '0x005F61B0 clears the separate byte at +0xA4',
         '0x005F61B0 preserves the reserved region from +0xA5 through +0xE3',
         '0x005F61B0 stores 5 at +0xE4',
         '0x005F61B0 stores 0x32 at +0xE8',
         '0x005F61B0 clears +0xEC',
         'CheckEvent(0, "copy-base"',
         'object.baseObject.DeletingDestroy005F6160(0)',
         'object.baseObject.DeletingDestroy005F6160(1)',
         'object.DeletingDestroy005F6190(0)',
         'object.DeletingDestroy005F6190(1)',
         'object.ScalarDestroy005F6250()',
         'object.historyLoggingEnabled == 1',
         'object.fieldA4 == 0xA5',
         'leaves a shared stream untouched when +0x9C is zero',
         'closes the shared stream before freeing the outer object',
         '0x005F6160 returns the embedded object with flags zero',
         '0x005F6160 restores the embedded vtable with flags zero',
         '0x005F6160 frees only the embedded object when bit zero is set',
         '0x005F6250 restores the embedded vtable after closing the stream',
         '0x005F6250 preserves the separate byte at +0xA4',
         '0x005F6190 restores the outer vtable with flags zero',
         '0x005F6190 closes the shared stream before freeing the outer object',
         'object.GetOwnerId005F62A0() == kOwnerId',
         'object.GetField98_005F6300() == 0xABCD1234',
         'object.SetOwnerIdAndName005F62B0(7, "Alice")',
         'kCopiedNameBytes = 0x3F',
         'CheckUncopiedOwnerNameByte',
         '0x005F62B0 leaves the final owner-name byte at +0x8F unchanged',
         '0x005F62B0 leaves the final owner-name byte unchanged after truncation',
         '0x005F62B0 leaves the final owner-name byte unchanged after the null fallback',
         'object.SetOwnerIdAndName005F62B0(11, nullptr)',
         '"Unknown"',
         'object.ownerName[sizeof("Unknown")] == \'N\'',
         'object.field98 == 0xABCD1234',
         'kAIHistoryPath[] = "c:\\\\aoeai.txt"',
         'kAIHistoryOpenMode[] = "wa"',
         'kAIHistoryStartupFormat[] = "Common AI History File Started %s"',
         'kAIHistoryIdOnlyFormat[] = "P#%d\\n"',
         'kAIHistoryDetailFormat[] = "P#%d %s: %s\\n"',
         'ResetHistoryDependencies',
         'nextOpenResult',
         'CommonAIHistoryFilterOwnerId_00680A3C',
         'CommonAIHistoryStream_00792A3C',
         'object.SetHistoryLoggingEnabled005F6310(1)',
         'object.SetHistoryLoggingEnabled005F6310(0)',
         'events.size() == 10',
         'startup writes the two exact history records',
         'enabling an already-open history stream is idempotent',
         'disabling clears the shared history stream',
         'disabling a null history stream does not close it',
         'a failed open still stores the enabled flag',
         'a failed open still retrieves and formats the current time',
         '0x005F63A0 suppresses a record for a different owner',
         '0x005F63A0 formats, writes, and flushes a matching owner',
         '0x005F63A0 suppresses a record when the stream is null',
         'AppendHistoryRecord005F63A0(&object, "action %d", 123)']
    ):
        assert token in ai_test, token

    cleanup_test_path = render_root / "pc_cleanup_test.cpp"
    assert cleanup_test_path.is_file()
    cleanup_test = cleanup_test_path.read_text(encoding="utf-8")
    for token in (
        "CleanupEvent",
        "VerifyLayoutContracts",
        "FillAlternating",
        "ReleaseRenderData",
        "CleanupRenderSupport_00586640",
        "ReleaseMemory_006139B4",
        "DecommitVirtualMemory_00543950",
        "FreeMemory_006137BE",
        "0x110",
        "0x384",
        "0x3AC",
        "0x3F0",
        "0x478",
        "0x4C0",
        "0x560",
        "0xBE8",
        "0xBEC",
        "0xBF0",
        "preservedLayerCounts",
    ):
        assert token in cleanup_test, token

    retail_test_path = render_root / "pc_loader_retail_test.cpp"
    assert retail_test_path.is_file()
    retail_test = retail_test_path.read_text(encoding="utf-8")
    for token in (
        "SetCurrentDirectoryA",
        "LoadRenderData",
        "DATA\\\\VIEW_ICM.DAT",
        "DATA\\\\STEMPLET.DAT",
        "DATA\\\\FilterMaps.dat",
        "DATA\\\\LightMaps.dat",
        "DATA\\\\PatternMasks.dat",
        "DATA\\\\blendomatic.dat",
        "DATA\\\\LoqMaps.dat",
        "411",
        "RenderDataLoadedFlag_00683CC0",
        "RenderDataTablePointer_00683C80",
        "freedPointers",
        "ReleaseRenderData",
        "CleanupRenderSupport_00586640",
        "ReleaseMemory_006139B4",
        "DecommitVirtualMemory_00543950",
        "dynamicSlpAllocations",
        "0x322e304eu",
        '"Dynamically GeneratedSLP"',
        "3380",
        "0x00300030",
        "456",
        "2921",
    ):
        assert token in retail_test, token

    memory_helper_test_path = memory_root / "pc_memory_helper_test.cpp"
    assert memory_helper_test_path.is_file()
    memory_helper_test = memory_helper_test_path.read_text(encoding="utf-8")
    for token in (
        "CheckedResult",
        "Import_VirtualFree_006350E8",
        "Import_HeapFree_00635250",
        "FindSmallBlockHeader_006178C8",
        "ReleaseSmallBlock_006178F3",
        "CrtProcessHeap_00679314C",
        "nullptr, 0x4000",
        "address, 0",
        "address, -1",
        "address, 0x1234",
        "heapFreeCalls[0].flags == 0",
        "nextSmallBlockHeader = nullptr",
        "nextSmallBlockHeader = smallBlockHeader",
        "header first",
        "pointer second",
    ):
        assert token in memory_helper_test, token

    conai_helpers_test_path = ai_root / "pc_conai_object_helpers_test.cpp"
    assert conai_helpers_test_path.is_file()
    conai_helpers_test = conai_helpers_test_path.read_text(encoding="utf-8")
    for token in (
        "0x005FC0C0",
        "0x005FC110",
        "0x005FC160",
        "0x005FC190",
        "0x005FC1B0",
        "0x005FC210",
        "0x005FC250",
        "0x005FC270",
        "0x005FC2A0",
        "0x005FC2B0",
        "0x005FC2C0",
        "0x005FC2D0",
        "0x005FC2E0",
        "0x005FC300",
        "0x005FD640",
        "0x005FD6A0",
        "0x005FD6C0",
        "0x005FD730",
        "0x005FD7B0",
        "0x005FD7C0",
        "0x005FD7D0",
        "0x005FD7E0",
        "0x005FD7F0",
        "0x005FD800",
        "0x005FD810",
        "0x005FD820",
        "0x005FD830",
        "0x005FD840",
        "kBaseVtable",
        "kDerivedVtable",
        "object.Construct005FD640()",
        "object.DeletingDestroy005FD6A0(0)",
        "object.DeletingDestroy005FD6A0(1)",
        "object.Construct005FD6C0(0x11, 0x22, 0x33, \"Alpha\", 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f)",
        "object.ConstructCopy005FD730(&source)",
        "object.ScalarDestroy005FD7B0()",
        "object.GetText005FD7C0()",
        "object.GetField50_005FD7D0()",
        "object.GetField54_005FD7E0()",
        "object.GetField58_005FD7F0()",
        "object.GetField5C_005FD800()",
        "object.GetField60_005FD810()",
        "object.GetField64_005FD820()",
        "object.GetField68_005FD830()",
        "object.SetField50_005FD840(8.0f)",
        "object.Construct005FC160()",
        "object.DeletingDestroy005FC190(0)",
        "object.DeletingDestroy005FC190(1)",
        "object.Construct005FC1B0(14.0f, 15.0f, 16.0f, 17.0f, 18.0f, 19.0f, 0x77, \"Delta\")",
        "object.ConstructCopy005FC210(&source)",
        "object.ScalarDestroy005FC250()",
        "ConAIObject::AreFieldsEqual005FC270",
        "object.GetField7C_005FC2A0()",
        "object.SetField74_005FC2B0(9)",
        "object.SetField78_005FC2C0(10)",
        "object.IncrementField7C_005FC2D0()",
        "object.DecrementField7C_005FC2E0()",
        "object.SetField7C_005FC300(11)",
        "component.DestroyFirstList005FC0C0()",
        "component.DestroySecondList005FC110()",
        "0x005FD640 returns the base object",
        "0x005FD6C0 returns the base object",
        "0x005FD730 returns the destination base object",
        "0x005FD7B0 returns the base object",
        "0x005FC160 returns the derived object",
        "0x005FC1B0 returns the derived object",
        "0x005FC210 returns the derived destination object",
        "0x005FC250 tail-transfers to the base scalar destructor and restores the base vtable",
        "0x005FC0C0 destroys all three first-list nodes",
        "0x005FC110 destroys all three second-list nodes",
        "0x005FC110 leaves the second-list sentinel unchanged when its count is zero",
    ):
        assert token in conai_helpers_test, token

    conai_serialize_test_path = ai_root / "pc_conai_component_serialize_test.cpp"
    assert conai_serialize_test_path.is_file()
    conai_serialize_test = conai_serialize_test_path.read_text(encoding="utf-8")
    for token in (
        "0x005FB450",
        "0x005FB92F",
        "0x00542AA0",
        "0x00553EA0",
        "0x00439380",
        "0x005812D0",
        "0x005FD4D0",
        "0x005629D0",
        "component.fieldF0 = 2",
        "component.field174 = 0",
        "component.Serialize005FB450(kSerializer)",
        '"0x005FB450 returns one"',
        '"0x005FB450 does not mutate the component"',
        '"0x005FB450 does not mutate first-list items"',
        '"0x005FB450 does not mutate second-list items"',
        '"0x005FB450 emits eight component transfers, one second-list count, and fifteen transfers per item"',
        '"0x005FB450 emits 84 total transfers for this fixture"',
        '"0x005FB450 invokes the five external item getters once per list item"',
        '"0x005FB450 preserves external getter order"',
        '"0x005FB450 passes the current list item to every external getter"',
        "serializerCalls.size() == 84",
        "getterCalls.size() == 25",
    ):
        assert token in conai_serialize_test, token

    conai_plan_helpers_test_path = ai_root / "pc_conai_plan_helpers_test.cpp"
    assert conai_plan_helpers_test_path.is_file()
    conai_plan_helpers_test = conai_plan_helpers_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for 0x005FBC10 through 0x005FBE0F.",
        "0x005FD840",
        "0x005FD850",
        "0x005FD860",
        "ConAIObject items[8];",
        "component.fieldF0 = 9;",
        "component.fieldF0 = -2147483647 - 1;",
        '"0x005FBC20 wraps an INT_MIN count to INT_MAX on removal"',
        "component.UpdateFirstList005FBC20(100, 80, 10.0f, 20.0f, 30.0f);",
        '"0x005FBC20 translates the safe item by all three deltas"',
        '"0x005FBC20 translates the lower-bound-failure item before removing it"',
        '"0x005FBC20 retains an item whose translated X is exactly half its width"',
        '"0x005FBC20 retains an item whose translated Y is exactly half its height"',
        '"0x005FBC20 retains an item whose translated right edge equals extent X minus one"',
        '"0x005FBC20 retains an item whose translated lower edge equals extent Y minus one"',
        '"0x005FBC20 removes exactly the three out-of-bounds items"',
        '"0x005FBC20 deletes the lower-bound-failure item first with flags value one"',
        '"0x005FBC20 deletes the height-overflow item second with flags value one"',
        '"0x005FBC20 deletes the width-overflow item third with flags value one"',
        '"0x005FBC20 decrements the count once per removed item"',
        "component.fieldF0 == 6",
        '"0x005FBC20 leaves the five retained items in one bidirectional ring"',
        "setterCalls.size() == 24",
        '{10, 20, 0, 1, 2}',
        '{10, 20, 1, 0, 2}',
        '{10, 20, 2, 1, 2}',
        '{10, 20, 1, 3, 2}',
        "16777217",
        "16777216.0f",
        '"0x005FBC20 compares the signed 32-bit extent before rounding it to float"',
        "16777220",
        "16777219.0f",
        '"0x005FBC20 compares the upper bound against the exact signed extent minus one"',
        '"invalid 0x005FBC20 arguments leave item translation fields unchanged"',
    ):
        assert token in conai_plan_helpers_test, token

    conai_plan_loader_test_path = ai_root / "pc_conai_plan_loader_test.cpp"
    assert conai_plan_loader_test_path.is_file()
    conai_plan_loader_test = conai_plan_loader_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for 0x005FB930.",
        "InitializeEmptyComponent(ConAIComponent &component)",
        "component.fieldF4.field6C = &component.fieldF4",
        "component.field178.field6C = &component.field178",
        'component.LoadPlan005FB930("NONE", 100, 80, 10.0f, 20.0f, 30.0f) == 1',
        '"0x005FB930 returns one for a NONE plan"',
        '"0x005FB930 stores its second argument at +0x308"',
        '"0x005FB930 stores its third argument at +0x30C"',
        '"0x005FB930 stores its fourth argument at +0x2FC"',
        '"0x005FB930 stores its fifth argument at +0x300"',
        '"0x005FB930 stores its sixth argument at +0x304"',
        '"a NONE plan clears one first-list item and both second-list items"',
        '"a NONE plan destroys the first-list item before both second-list items"',
        'component.LoadPlan005FB930("", 100, 80, 10.0f, 20.0f, 30.0f) == 1',
        '"0x005FB930 replaces an empty plan name with NULL"',
        'component.LoadPlan005FB930("missing.plan", 100, 80, 10.0f, 20.0f, 30.0f) == 0',
        '"0x005FB930 returns zero when the plan stream cannot be opened"',
        '"the loading history record passes the original plan name"',
        "historyCalls[0].identity == static_cast<AIObjectIdentity *>(&component)",
        '"0x005FB930 leaves the byte after its 0x3F-byte plan-name span unchanged"',
        '"0x005FB930 opens the copied plan name in read mode"',
        '"a failed open reads, scans, and closes nothing"',
        '"  // leading-space comment"',
        '"1.0 2.0 3.0 999.0 4.0 5.0 77 House"',
        '"1.0 2.0 7.0 888.0 8.0 9.0 78 Duplicate"',
        '"5.0 6.0 7.0 888.0 8.0 9.0 88 Town"',
        'component.LoadPlan005FB930("site.tmp", 100, 80, 10.0f, 20.0f, 30.0f) == 1',
        '"0x005FB930 prefix-scans every line and row-scans the three non-comment lines"',
        '"0x005FB930 prefix-scans each complete input line"',
        '"0x005FB930 row-scans every non-comment line"',
        '"0x005FB930 closes the opened plan stream once"',
        '"0x005FB930 searches the copied plan name for .tmp"',
        '"0x005FB930 allocates two 0x80-byte objects and suppresses the duplicate row"',
        "first.field50 == 11.0f",
        "first.field54 == 22.0f",
        "first.field58 == 33.0f",
        "first.field5C == 999.0f",
        "first.field60 == 4.0f",
        "first.field64 == 5.0f",
        "first.field04 == 77",
        "second.field5C == 888.0f",
        '"0x005FB930 appends retained items to the first-list ring"',
    ):
        assert token in conai_plan_loader_test, token

    conai_query_test_path = ai_root / "pc_conai_query_methods_test.cpp"
    assert conai_query_test_path.is_file()
    conai_query_test = conai_query_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for 0x005FBE10 through 0x005FBF6F.",
        "0x005812D0",
        "0x005CA680",
        "kNoMatch = 0xFFFFFFFFu",
        "InitializeItem(items[0], 1.0f, 2.0f, 100)",
        "InitializeItem(items[1], 1.0f, 2.0f, 200)",
        "InitializeItem(items[2], 3.0f, 4.0f, 300)",
        "component.fieldF0 = 0",
        "component.MatchQuerySetField78_005FBE10(&query, 77)",
        '"0x005FBE10 updates the first matching item\'s field at +0x78"',
        '"0x005FBE10 does not update a later duplicate match"',
        "component.MatchQueryGetField0C_005FBE60(&query, 1)",
        '"0x005FBE60 returns the first matching item\'s field at +0x0C"',
        '"0x005FBE60 calls getter 0x005812D0 first"',
        '"0x005FBE60 calls method 0x005CA680 second with -1"',
        "component.MatchQueryGetField0C_005FBE60(&query, 0)",
        '"0x005FBE60 does not decrement +0x7C when its second argument is zero"',
        "component.MatchQueryGetField0C_005FBE60(&query, 1)",
        '"0x005FBE60 returns -1 when no item matches"',
        "component.MatchPositionGetField0C_005FBEE0(1.0f, 2.0f, 0)",
        '"0x005FBEE0 returns the first position match\'s field at +0x0C"',
        "component.MatchPositionGetField0C_005FBEE0(3.0f, 4.0f, 1)",
        '"0x005FBEE0 decrements +0x7C when its third argument is one"',
        "component.MatchPositionGetField0C_005FBEE0(9.0f, 9.0f, 1)",
        '"0x005FBEE0 returns -1 when no position matches"',
        "externalCalls.size() == 2",
        "externalCalls.empty()",
    ):
        assert token in conai_query_test, token

    conai_position_test_path = ai_root / "pc_conai_position_lookup_test.cpp"
    assert conai_position_test_path.is_file()
    conai_position_test = conai_position_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for 0x005FBF70 through 0x005FC0BF.",
        "InitializeItem(firstItems[0], 1.0f, 2.0f, 3)",
        "InitializeItem(firstItems[1], 5.0f, 6.0f, 20)",
        "InitializeItem(secondItems[0], 1.0f, 2.0f, 1)",
        "InitializeItem(secondItems[1], 5.0f, 6.0f, 30)",
        "component.fieldF0 = -11",
        "component.field174 = 13",
        'component.FindPositionFirstOrSecondList_005FBFD0(1.0f, 2.0f) == &firstItems[0]',
        '"0x005FBFD0 prefers the first-list position match over a later second-list duplicate"',
        'component.FindPositionSecondList_005FC070(1.0f, 2.0f) == &secondItems[0]',
        '"0x005FC070 finds the first second-list match"',
        'component.FindPositionFirstOrSecondList_005FBFD0(9.0f, 9.0f) == nullptr',
        '"0x005FBFD0 returns null when both lists miss the position"',
        "component.MatchPositionIncrementField7C_005FBF70(1.0f, 2.0f, 3)",
        '"0x005FBF70 increments the first-list match\'s field at +0x7C three times"',
        "component.MatchPositionDecrementField7C_005FBFA0(1.0f, 2.0f, 2)",
        '"0x005FBFA0 decrements the first-list match\'s field at +0x7C twice"',
        'component.FindPositionFirstOrSecondList_005FBFD0(9.0f, 10.0f) == nullptr',
        '"positive-count wrappers make no mutation after both lists miss"',
        '"0x005FBF70 falls back to a second-list match after the first list misses"',
        '"0x005FBFA0 clamps the decrement of +0x7C at zero"',
        "component.fieldF4.field6C = nullptr",
        '"0x005FBFD0 skips a null first-list head and reaches the second list"',
        "component.fieldF4.field6C = &component.fieldF4",
        '"0x005FBFD0 handles empty self-linked sentinels"',
    ):
        assert token in conai_position_test, token

    sub_list_test_path = core_root / "pc_sub_list_lifecycle_test.cpp"
    assert sub_list_test_path.is_file()
    sub_list_test = sub_list_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for 0x005FD970, 0x005FD970's setup callees,",
        "0x005FD9B0, 0x005FD9D0, 0x005FDA00, 0x005FDA30, and 0x005FDB90.",
        "offsetof(SubList, m_field18) == 0x18",
        "offsetof(SubList, m_field1C) == 0x1C",
        "offsetof(SubList, m_field34) == 0x34",
        "offsetof(SubList, m_field3D) == 0x3D",
        "CallSubListCreateSubList_005FDBE0",
        "CallSubListField10Method_005FDE90",
        "CallSubListField14Method_005FDF10",
        "CallSubListItemDeletingDestroy",
        "FreeMemory_006137BE",
        "ReadGuardedBytes_00542850",
        "LoadSubListItems_00601510",
        "ResolveEntityByIndex_004D13A0",
        'object.StreamSetup005FDA30(nullptr, &serializationContext) == 1',
        '"0x005FDA30 returns one"',
        '"0x005FDA30 clears +0x04"',
        '"0x005FDA30 stores its second argument at +0x08"',
        '"0x005FDA30 reads one byte into +0x0C"',
        '"0x005FDA30 reads +0x10"',
        '"0x005FDA30 reads +0x14"',
        '"0x005FDA30 reads +0x18"',
        '"0x005FDA30 reads +0x1C"',
        '"0x005FDA30 reads +0x20"',
        '"0x005FDA30 reads +0x24"',
        '"0x005FDA30 reads +0x28"',
        '"0x005FDA30 reads +0x2C"',
        '"0x005FDA30 reads or clears +0x3D according to the retail comparison"',
        '"0x005FDA30 reads +0x3C"',
        '"0x005FDA30 stores virtual slot 3\'s result at +0x34"',
        '"0x005FDA30 resolves +0x30 through context +0x08, world +0xFC, holder +0x04, and the read index"',
        '"0x005FDA30 resolves +0x38 through 0x004D13A0"',
        '"0x005FDA30 calls 0x00601510 once"',
        '"0x005FDA30 calls 0x004D13A0 once"',
        '"0x005FDA30 passes its serialization context to 0x004D13A0"',
        '"0x005FDA30 passes the final two-byte stream value to 0x004D13A0"',
        '"0x005FDA30 loads the collection at +0x34"',
        'readEvents.size() == 13',
        '"0x005FDA30 performs thirteen guarded reads"',
        '"0x005FDA30 returns one on the sentinel path"',
        '"0x005FDA30 converts the -1 +0x10 stream value to zero"',
        '"0x005FDA30 converts the -1 +0x14 stream value to zero"',
        'object.PlayerSetup005FDB90(context) == 1',
        '"0x005FDB90 returns one"',
        '"0x005FDB90 clears +0x04"',
        '"0x005FDB90 stores its argument at +0x08"',
        '"0x005FDB90 clears +0x0C"',
        '"0x005FDB90 clears +0x10"',
        '"0x005FDB90 clears +0x14"',
        '"0x005FDB90 preserves +0x18"',
        '"0x005FDB90 preserves +0x1C"',
        '"0x005FDB90 clears +0x20 through +0x30"',
        '"0x005FDB90 stores virtual slot 3\'s result at +0x34"',
        '"0x005FDB90 clears +0x38"',
        '"0x005FDB90 clears +0x3C"',
        '"0x005FDB90 clears +0x3D"',
        'object.Construct005FD970(ignoredFirst, serializationContext, 1) == &object',
        '"0x005FD970 calls 0x005FDA30, whose virtual slot 3 receives the serialization context"',
        'object.Construct005FD970(ignoredFirst, serializationContext, 0) == &object',
        '"0x005FD970 skips 0x005FDA30 when its third argument is zero"',
        'object.Construct005FD9D0(serializationContext, 1) == &object',
        '"0x005FD9D0 calls 0x005FDB90, whose virtual slot 3 receives its first argument"',
        'object.Construct005FD9D0(serializationContext, 0) == &object',
        '"0x005FD9D0 skips 0x005FDB90 when its second argument is zero"',
        "object.Teardown005FDA00();",
        '"0x005FDA00 calls both +0x10 and +0x14 methods before destroying +0x34 with flags one"',
        "object.DeletingDestroy005FD9B0(0) == &object",
        '"0x005FD9B0 tears down without freeing when bit zero is clear"',
        "object.DeletingDestroy005FD9B0(1) == &object",
        '"0x005FD9B0 frees the object after teardown when bit zero is set"',
        "object.DeletingDestroy005FD9B0(2) == &object",
        '"0x005FD9B0 does not free when only a bit above bit zero is set"',
        "PASS: SubList lifecycle at 0x005FD970 through 0x005FDBDF",
    ):
        assert token in sub_list_test, token

    sub_list_collection_test_path = core_root / "pc_sub_list_collection_test.cpp"
    assert sub_list_collection_test_path.is_file()
    sub_list_collection_test = sub_list_collection_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for 0x005FDBE0, 0x005FDC50, 0x005FDCA0, and",
        "0x005FDDD0.",
        'offsetof(SerializedReference, identifier) == 0x4',
        'offsetof(Field30Reference, identifier) == 0x2',
        'offsetof(Field38Reference, identifier) == 0x72',
        'object.CreateSubList_005FDBE0(callerArgument) == collection',
        '"0x005FDBE0 returns the newly allocated collection"',
        'requestedAllocationSize == 12',
        '"0x005FDBE0 allocates twelve bytes"',
        '"0x005FDBE0 constructs the collection with +0x08, not its stack argument"',
        'object.CreateSubList_005FDBE0(callerArgument) == nullptr',
        '"0x005FDBE0 propagates allocation failure"',
        '"0x005FDBE0 still requests twelve bytes on the failure path"',
        '"0x005FDBE0 does not construct a null allocation"',
        "object.ResolveReferencesAndRefreshItems_005FDC50();",
        '"0x005FDC50 stores the resolved first reference at +0x10"',
        '"0x005FDC50 reads the first resolved object\'s +0x04 identifier"',
        '"0x005FDC50 clears +0x14 when reference resolution returns null"',
        '"0x005FDC50 leaves +0x1C unchanged after a failed resolution"',
        '"0x005FDC50 resolves two references and refreshes one collection"',
        '"0x005FDC50 skips both resolver and collection calls for null references"',
        "object.Serialize_005FDCA0(reinterpret_cast<void *>(static_cast<std::uintptr_t>(serializer)));",
        '"0x006014B0 installs collection vtable 0x0064A140"',
        '"0x006014B0 clears the collection head at +0x08"',
        '"0x005FDCA0 performs fourteen direct transfers, one collection call, and one collection terminator"',
        '"0x006015A0 emits a two-byte zero collection terminator"',
        '"0x005FDCA0 serializes the collection after thirteen direct transfers"',
        '"0x005FDCA0 emits the +0x38 reference identifier after collection serialization"',
        '"0x005FDCA0 has thirteen direct transfers before collection serialization"',
        '"0x005FDCA0 emits the direct transfers in retail order"',
        'object.GetField4LowWord_005FDDD0() == 0x6789',
        '"0x005FDDD0 returns the signed 16-bit field at +0x04"',
        "PASS: SubList collection at 0x005FDBE0 through 0x005FDDD0",
    ):
        assert token in sub_list_collection_test, token

    sub_list_targets_test_path = core_root / "pc_sub_list_targets_test.cpp"
    assert sub_list_targets_test_path.is_file()
    sub_list_targets_test = sub_list_targets_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for 0x005FDDF0, 0x005FDE00, 0x005FDE40,",
        "0x005FDE90, and 0x005FDF10.",
        "offsetof(PCSubListResolverSource, lookupContextAt8C) == 0x8C",
        "offsetof(PCSubListTarget, identifier) == 0x04",
        "offsetof(PCSubListTarget, stateAt48) == 0x48",
        "object.ReturnFalseTwoArguments_005FDDF0(&ignoredOne, &ignoredTwo) == false",
        '"0x005FDDF0 returns false and ignores both arguments"',
        "object.ReturnFalseTwoArguments_005FDDF0(nullptr, nullptr) == false",
        '"0x005FDDF0 also returns false for null arguments"',
        "targetA.stateAt48 = 7",
        "ineligibleTarget.stateAt48 = 6",
        "object.InvalidateTargets_005FDE00() == true",
        '"0x005FDE00 clears +0x10 when its target state is at least seven"',
        '"0x005FDE00 gives +0x10 a null target and -1 identifier"',
        '"0x005FDE00 leaves +0x14 unchanged when its target state is below seven"',
        "events.size() == 3",
        '"0x005FDE00 invokes only the eligible +0x10 setter"',
        '"0x005FDE00 reaches the +0x10 setter through the observed virtual slot"',
        '"0x005FDE00 returns true on the reverse eligibility case"',
        '"0x005FDE00 clears +0x14 when its target state is at least seven"',
        '"0x005FDE00 invokes only the eligible +0x14 setter"',
        '"0x005FDE00 reaches the +0x14 setter through the observed virtual slot"',
        "object.InvalidateTargetsAndEvaluateCollection_005FDE40() == true",
        '"0x005FDE40 conditionally clears both targets"',
        '"0x005FDE40 evaluates the collection\'s first item after clearing both targets"',
        '"0x005FDE40 returns true when the collection is empty and +0x0C is one"',
        '"0x005FDE40 makes no virtual or dependency calls for empty ineligible targets"',
        '"0x005FDE40 returns false when the collection is empty and +0x0C is zero"',
        "object.SetField10_005FDE90(&targetA)",
        '"0x005FDE90 stores a new non-null target at +0x10"',
        '"0x005FDE90 does not resolve an old target when +0x10 is null"',
        '"0x005FDE90 attaches the new target with context, +0x04, and zero"',
        "object.SetField10_005FDE90(&targetB)",
        '"0x005FDE90 resolves, detaches, and attaches when both targets differ"',
        "object.SetField10_005FDE90(nullptr)",
        '"0x005FDE90 stores -1 at +0x18 for a null target"',
        '"0x005FDE90 performs no dependency calls when the target is equal"',
        "object.SetField14_005FDF10(&targetB)",
        '"0x005FDF10 stores a new non-null target at +0x14"',
        "object.SetField14_005FDF10(nullptr)",
        '"0x005FDF10 stores -1 at +0x1C for a null target"',
        '"0x005FDF10 performs no dependency calls when the target is equal"',
        "PASS: SubList targets at 0x005FDDF0 through 0x005FDF8F",
    ):
        assert token in sub_list_targets_test, token

    sub_list_master_notification_test_path = core_root / "pc_sub_list_master_notification_test.cpp"
    assert sub_list_master_notification_test_path.is_file()
    sub_list_master_notification_test = sub_list_master_notification_test_path.read_text(encoding="utf-8")
    for token in (
        "the PC counterpart of",
        "SubList::func_0013C0D0",
        'void CallSubListEventMethod44_005FDF90(SubList *self, void *world, void *currentMaster, void *masterRecord)',
        'void CallSubListCollectionEventMethod1C_005FDF90(void *list, void *world, void *currentMaster, void *masterRecord)',
        "void CallPlayerNotificationMethod4C_005FDF90(void *player, std::int32_t notification)",
        "offsetof(PCSubListMasterObjects, recordsAt04) == 0x04",
        "offsetof(PCSubListMasterObjects, countAt08) == 0x08",
        "offsetof(PCSubListMasterRecord, identifierAt06) == 0x06",
        "offsetof(PCSubListMasterRecord, candidateAt34) == 0x34",
        "offsetof(PCSubListMasterRecord, candidateAt38) == 0x38",
        "offsetof(PCSubListMasterRecord, candidateAt3C) == 0x3C",
        "offsetof(PCSubListMasterRecord, candidateAt40) == 0x40",
        "offsetof(PCSubListMasterWorld, masterObjectsAtFC) == 0xFC",
        "offsetof(SubList, m_field30) == 0x30",
        "offsetof(SubList, m_field34) == 0x34",
        'object.UpdateMaster_005FDF90(&world)',
        '"0x005FDF90 uses the null-current fallback with exactly two event calls"',
        '"0x005FDF90 uses the null-object-header fallback with exactly two event calls"',
        '"0x005FDF90 makes no event calls when no master record matches"',
        '"0x005FDF90 sends three events for a matching master record"',
        '"0x005FDF90 notifies the player through virtual slot +0x4C"',
        '"0x005FDF90 dispatches this through virtual slot +0x44 with world, current, and record"',
        '"0x005FDF90 dispatches the collection through virtual slot +0x1C with world, current, and record"',
        '"0x005FDF90 replaces +0x30 with the matched record"',
        '"0x005FDF90 retains the fourth candidate and sends all three events"',
        '"0x005FDF90 retains the non-zero fourth candidate after no player type matches"',
        '"0x005FDF90 updates +0x30 when the retained fourth candidate is non-zero"',
        '"0x005FDF90 suppresses the player event when all candidates mismatch and +0x40 is zero"',
        '"0x005FDF90 treats a zero signed count as no matching record"',
        '"0x005FDF90 treats a negative signed count as no matching record"',
        "PASS: SubList master notification at 0x005FDF90 through 0x005FE06F",
    ):
        assert token in sub_list_master_notification_test, token

    sub_list_action_name_test_path = core_root / "pc_sub_list_action_name_accessors_test.cpp"
    assert sub_list_action_name_test_path.is_file()
    sub_list_action_name_test = sub_list_action_name_test_path.read_text(encoding="utf-8")
    for token in (
        "0x005FE070, 0x005FE190, 0x005FE1A0,",
        "0x005FE1B0, and 0x005FE1C0.",
        'const char *const actionNames[16]',
        '"MoveNoSearch"',
        'void CheckActionName(SubList &object, std::uint8_t action, const char *expected)',
        "object.GetActionName_005FE070(destination)",
        "std::memcmp(destination, expected, copiedSize) == 0",
        "0x005FE070 copies the selected action name and terminator",
        "0x005FE070 leaves every byte after the terminator unchanged",
        "object.GetField20Float_005FE190() == 12.5f",
        '"0x005FE190 returns the float at +0x20"',
        "object.GetField24Float_005FE1A0() == -3.25f",
        '"0x005FE1A0 returns the float at +0x24"',
        "object.GetField28Float_005FE1B0() == 7.75f",
        '"0x005FE1B0 returns the float at +0x28"',
        "object.SetField3C_005FE1C0(0x5C)",
        '"0x005FE1C0 stores its byte argument at +0x3C"',
        "objectBytes[0x3B] == kFill && objectBytes[0x3D] == kFill",
        '"0x005FE1C0 changes only the byte at +0x3C"',
        "PASS: SubList action-name and field accessors at 0x005FE070 through 0x005FE1CF",
    ):
        assert token in sub_list_action_name_test, token

    sub_list_target_resolvers_test_path = core_root / "pc_sub_list_target_resolvers_constructors_test.cpp"
    assert sub_list_target_resolvers_test_path.is_file()
    sub_list_target_resolvers_test = sub_list_target_resolvers_test_path.read_text(encoding="utf-8")
    for token in (
        "0x005FE1D0, 0x005FE1F0, 0x005FE210, and",
        "0x005FE240.",
        "constexpr std::uintptr_t kDerivedVtable = 0x006499EC;",
        "void CallSubListConstruct005FD970(SubList *self, void *argument04, void *argument08, std::uint32_t argument00C)",
        "void CallSubListConstruct005FD9D0(SubList *self, void *argument04, std::uint32_t argument008)",
        "object.ResolveField18Target_005FE1D0() == nullptr",
        '"0x005FE1D0 returns null for a negative +0x18 identifier"',
        "object.ResolveField18Target_005FE1D0() == resolvedTarget",
        '"0x005FE1D0 resolves identifier zero through 0x00411460"',
        '"0x005FE1D0 follows context +0x08, context +0x0C, and source +0x8C"',
        '"0x005FE1D0 passes +0x18 to 0x00411460"',
        "object.ResolveField1CTarget_005FE1F0() == nullptr",
        '"0x005FE1F0 returns null for a negative +0x1C identifier"',
        "object.ResolveField1CTarget_005FE1F0() == resolvedTarget",
        '"0x005FE1F0 resolves identifier zero through 0x00411460"',
        '"0x005FE1F0 passes +0x1C to 0x00411460"',
        "object.ConstructDerivedSubList_005FE210(masterFirst, masterSecond) == &object",
        '"0x005FE210 passes both arguments to the master constructor and enables setup"',
        '"0x005FE210 installs derived vtable 0x006499EC"',
        "object.ConstructDerivedParameterSubList_005FE240(parameterContext, argument008, argument00C, argument010, argument014) == &object",
        '"0x005FE240 passes its first argument and setup one to the player constructor"',
        '"0x005FE240 stores argument two at +0x30"',
        '"0x005FE240 stores argument three at +0x20"',
        '"0x005FE240 stores argument four at +0x24"',
        '"0x005FE240 stores argument five at +0x28"',
        "PASS: SubList target resolvers and derived constructors at 0x005FE1D0 through 0x005FE27F",
    ):
        assert token in sub_list_target_resolvers_test, token

    sub_list_move_wait_test_path = core_root / "pc_sub_list_move_wait_selector_005fe280_test.cpp"
    assert sub_list_move_wait_test_path.is_file()
    sub_list_move_wait_test = sub_list_move_wait_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for the Move-or-Wait selector at 0x005FE280.",
        "constexpr std::uint8_t kWait = 2;",
        "constexpr std::uint8_t kMove = 11;",
        "struct SetActionEvent",
        "void CallSubListSetAction_005FE2D0(SubList *self, std::int32_t action)",
        "void Select(SubList &object, std::uint8_t argument, std::int32_t expectedAction, const char *what)",
        "Check(setActionEvents.size() == 1, what)",
        "Check(setActionEvents[0].self == &object, what)",
        "Check(setActionEvents[0].action == expectedAction, what)",
        "offsetof(SubList, m_field20) == 0x20",
        "offsetof(SubList, m_field24) == 0x24",
        'Select(object, 0, kWait, "0x005FE280 sends Wait when its argument is false")',
        'object.m_field20_float = -0.0f',
        'Select(object, 1, kMove, "0x005FE280 treats negative zero as nonnegative")',
        'object.m_field20_float = 1.0f',
        'object.m_field24_float = 1.0f',
        'Select(object, 1, kMove, "0x005FE280 sends Move for two positive fields")',
        'object.m_field20_float = -1.0f',
        'Select(object, 1, kWait, "0x005FE280 sends Wait for a negative field at +0x20")',
        'object.m_field20_float = 1.0f',
        'object.m_field24_float = -1.0f',
        'Select(object, 1, kWait, "0x005FE280 sends Wait for a negative field at +0x24")',
        'object.m_field20_float = nan',
        'Select(object, 1, kWait, "0x005FE280 sends Wait for NaN at +0x20")',
        'object.m_field20_float = 1.0f',
        'object.m_field24_float = nan',
        'Select(object, 1, kWait, "0x005FE280 sends Wait for NaN at +0x24")',
        'object.m_field20_float = nan',
        'object.m_field24_float = nan',
        'Select(object, 1, kWait, "0x005FE280 sends Wait for NaN at both compared fields")',
        'PASS: SubList Move-or-Wait selector at 0x005FE280',
    ):
        assert token in sub_list_move_wait_test, token

    sub_list_action_setter_test_path = core_root / "pc_sub_list_action_setter_005fe2d0_test.cpp"
    assert sub_list_action_setter_test_path.is_file()
    sub_list_action_setter_test = sub_list_action_setter_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for the action setter at 0x005FE2D0.",
        "enum class EventKind : std::uint8_t",
        "ClearCollection",
        "ContextSlot40",
        "CoordinateLookup",
        "CoordinateTransform",
        "Allocate",
        "Construct",
        "Add",
        "SetActionFallback",
        "struct ClearEvent",
        "struct ContextEvent",
        "struct LookupEvent",
        "struct TransformEvent",
        "struct AllocateEvent",
        "struct ConstructEvent",
        "struct AddEvent",
        "struct SetActionFallbackEvent",
        "constexpr std::uint32_t kActionObjectSize = 0x44;",
        "constexpr float kConstructorField40 = 0.3f;",
        "bool constructorReturnsNull = false;",
        "void CallSubListCollectionClear_006015E0(ListItem *list)",
        "void CallSubListContextObjectSlot40(void *object, void *argument)",
        "void *CallSubListCoordinateLookup_0057EE00(void *lookupContext, void *source)",
        "bool CallSubListCoordinateTransform_0057B7E0(void *lookup, void *field38, void *field3C, std::uint32_t x,",
        "void *CallSubListActionConstructor_005FFCA0(void *memory, void *context, std::uint32_t field20, std::uint32_t field24,",
        "void CallSubListCollectionAdd_00601C20(ListItem *list, void *item)",
        "void CallSubListSetAction_005FE2D0(SubList *self, std::int32_t action)",
        "self->SetAction_005FE2D0(static_cast<std::uint8_t>(action));",
        "offsetof(PCSubListLookupOwner, lookupContextAt74) == 0x74",
        "offsetof(PCSubListStreamContext, field38) == 0x38",
        "offsetof(PCSubListStreamContext, field3C) == 0x3C",
        "offsetof(PCSubListWorld, field18) == 0x18",
        "offsetof(PCSubListWorld, entityGroupsAtFC) == 0xFC",
        "offsetof(TechnologyTreeStateObject, lookupOwner424) == 0x424",
        "TechnologyTreeStatePointer_007912A0 = &globalState;",
        "object.SetAction_005FE2D0(7);",
        "object.SetAction_005FE2D0(2);",
        "object.SetAction_005FE2D0(4);",
        "object.SetAction_005FE2D0(11);",
        "lookupEvents[0].source == &world",
        "allocation failure recursively sets Wait, which stores action 2 at +0x0C",
        "constructorReturnsNull = true;",
        "a null constructor result recursively stores Wait at +0x0C",
        "Search follows global +0x424, owner +0x74, and passes world +0x08 to 0x0057EE00",
        "the recursive Wait call clears the collection again while action 11 is still stored",
        "the recursive Wait call clears again while action 4 is still stored",
        "PASS: SubList action setter at 0x005FE2D0 through 0x005FE47F",
    ):
        assert token in sub_list_action_setter_test, token

    sub_list_header_path = PROJECT_ROOT / "include" / "sub_list.h"
    assert sub_list_header_path.is_file()
    sub_list_header = sub_list_header_path.read_text(encoding="utf-8")
    for token in (
        "struct PCSubListStreamContext",
        "struct PCSubListWorld",
        "struct PCSubListEntityGroup",
        "SubList *Construct005FD970(void *argument04, void *argument08, std::uint32_t argument00C);",
        "SubList *Construct005FD9D0(void *argument04, std::uint32_t argument008);",
        "SubList *DeletingDestroy005FD9B0(std::uint32_t deletingFlags);",
        "int StreamSetup005FDA30(void *argument04, void *argument08);",
        "int PlayerSetup005FDB90(void *argument04);",
        "void Teardown005FDA00();",
        "void *CallSubListCreateSubList_005FDBE0(SubList *self, void *argument);",
        "void CallSubListField10Method_005FDE90(SubList *self, void *argument04);",
        "void CallSubListField14Method_005FDF10(SubList *self, void *argument04);",
        "void CallSubListItemDeletingDestroy(void *item, std::uint32_t deletingFlags);",
        "void FreeMemory_006137BE(void *pointer);",
        "void ReadGuardedBytes_00542850(void *serializationContext, void *destination, std::uint32_t count);",
        "void LoadSubListItems_00601510(ListItem *list, void *serializationContext);",
        "void *ResolveEntityByIndex_004D13A0(void *serializationContext, std::uint16_t index);",
        "void *CreateSubList_005FDBE0(void *argument04);",
        "void ResolveReferencesAndRefreshItems_005FDC50();",
        "void Serialize_005FDCA0(void *serializer);",
        "short GetField4LowWord_005FDDD0();",
        "void *AllocateMemory_006137B0(std::uint32_t size);",
        "void ConstructSubListCollection_006014B0(void *collection, void *context);",
        "void IterateSubListCollection_00601580(ListItem *list);",
        "void SerializeSubListCollection_006015A0(ListItem *list, std::uint32_t serializer);",
        "void *ResolveReferencedObject_004D1380(void *context, void *reference);",
        "void TransferSerializationData_00542AA0(std::uint32_t serializer, const void *source, "
        "std::uint32_t size);",
        "bool ReturnFalseTwoArguments_005FDDF0(void *argument04, void *argument08);",
        "bool InvalidateTargets_005FDE00();",
        "bool InvalidateTargetsAndEvaluateCollection_005FDE40();",
        "void SetField10_005FDE90(void *target);",
        "void SetField14_005FDF10(void *target);",
        "void CallSubListSetField10Method_005FDE90(SubList *self, void *target);",
        "void CallSubListSetField14Method_005FDF10(SubList *self, void *target);",
        "bool CallSubListFirstCollectionItemMethod_005FDE40(void *item);",
        "void *ResolveTargetById_00411460(void *lookupContext, std::int32_t identifier);",
        "void InvokeTargetDetachMethodD0(void *target, void *context);",
        "void InvokeTargetAttachMethodCC(void *target, void *context, std::uint16_t word04, std::uint32_t flags);",
        "struct PCSubListMasterObjects",
        "struct PCSubListMasterRecord",
        "struct PCSubListMasterWorld",
        "struct PCSubListPlayer",
        "void UpdateMaster_005FDF90(void *world);",
        "void CallSubListEventMethod44_005FDF90(SubList *self, void *world, void *currentMaster, void *masterRecord);",
        "void CallSubListCollectionEventMethod1C_005FDF90(void *list, void *world, void *currentMaster, void *masterRecord);",
        "void CallPlayerNotificationMethod4C_005FDF90(void *player, std::int32_t notification);",
        "void CallSubListSetAction_005FE2D0(SubList *self, std::int32_t action);",
        "void GetActionName_005FE070(void *destination);",
        "float GetField20Float_005FE190();",
        "float GetField24Float_005FE1A0();",
        "float GetField28Float_005FE1B0();",
        "void SetField3C_005FE1C0(std::uint8_t value);",
        "void SelectMoveOrWait_005FE280(std::uint8_t argument);",
        "void SetAction_005FE2D0(std::uint8_t action);",
        "void *ResolveField18Target_005FE1D0();",
        "void *ResolveField1CTarget_005FE1F0();",
        "SubList *ConstructDerivedSubList_005FE210(void *argument04, void *argument08);",
        "SubList *ConstructDerivedParameterSubList_005FE240(void *argument04, std::uint32_t argument008, std::uint32_t argument00C,",
        " std::uint32_t argument010, std::uint32_t argument014);",
        "void CallSubListSetAction_005FE2D0(SubList *self, std::int32_t action);",
        "void CallSubListCollectionClear_006015E0(ListItem *list);",
        "void CallSubListContextObjectSlot40(void *object, void *argument);",
        "void *CallSubListCoordinateLookup_0057EE00(void *lookupContext, void *source);",
        "bool CallSubListCoordinateTransform_0057B7E0(void *lookup, void *field38, void *field3C, std::uint32_t x,",
        "void *CallSubListActionConstructor_005FFCA0(void *memory, void *context, std::uint32_t field20, std::uint32_t field24,",
        "void CallSubListCollectionAdd_00601C20(ListItem *list, void *item);",
        "void SetAction_005FE2D0(std::uint8_t action);",
        "struct PCSubListLookupOwner",
        "void CallSubListConstruct005FD970(SubList *self, void *argument04, void *argument08, std::uint32_t argument00C);",
        "void CallSubListConstruct005FD9D0(SubList *self, void *argument04, std::uint32_t argument008);",
    ):
        assert token in sub_list_header, token

    assert "CallSubListStreamSetup_005FDA30" not in sub_list_header
    assert "CallSubListPlayerSetup_005FDB90" not in sub_list_header

    build_ai_test_path = ai_root / "pc_build_ai_constructors_test.cpp"
    assert build_ai_test_path.is_file()
    build_ai_test = build_ai_test_path.read_text(encoding="utf-8")
    for token in (
        "// Native behavior coverage for 0x005FC310 and 0x005FD350.",
        "sizeof(BuildAIListComponent) == 0xB0",
        "sizeof(BuildAIComponent) == 0x5C0",
        "kBuildAIModuleTypeId = 0x3E9",
        "kIgnoredArgument008 = 0x51AA51AA",
        "list.Construct005FD350() == &list",
        '"0x005FD350 initializes the three identifier fields through the base constructor"',
        '"0x005FD350 leaves the remainder of the base text buffer unchanged"',
        '"0x005FD350 clears both base link fields"',
        '"0x005FD350 stores -1 at +0x74"',
        '"0x005FD350 stores -1 at +0x8C, +0x90, +0x94, and +0x98"',
        '"0x005FD350 stores -1 at +0xA4"',
        "component.Construct005FC310(kOwnerId, kIgnoredArgument008) == &component",
        '"0x005FC310 stores module type 0x3E9 in the identity object"',
        '"0x005FC310 stores its first argument as the owner ID"',
        '"0x005FC310 performs one bounded 0x3F-byte BuildAI identity copy"',
        '"0x005FC310 leaves +0x1A0 unchanged"',
        '"0x005FC310 clears +0x1A4"',
        '"0x005FC310 writes one empty region followed by three retail None regions"',
        '"0x005FC310 clears the five +0x5AC-series fields and reserves +0x5C0 for its caller"',
    ):
        assert token in build_ai_test, token

    build_ai_header_path = ai_root / "build_ai.h"
    assert build_ai_header_path.is_file()
    build_ai_header = build_ai_header_path.read_text(encoding="utf-8")
    for token in (
        "struct BuildAIListComponent : ConAIObject",
        "struct BuildAIComponent : AIObjectIdentity",
        "offsetof(BuildAIListComponent, fieldAC) == 0x0AC",
        "sizeof(BuildAIListComponent) == 0xB0",
        "offsetof(BuildAIComponent, fieldF0) == 0x0F0",
        "offsetof(BuildAIComponent, field1A0) == 0x1A0",
        "offsetof(BuildAIComponent, field1A4) == 0x1A4",
        "offsetof(BuildAIComponent, field1A8) == 0x1A8",
        "std::uint32_t field5AC[5];",
        "sizeof(BuildAIComponent::field5AC) == 0x14)",
        "sizeof(BuildAIComponent::field1A8[0]) == 0x101",
        "sizeof(BuildAIComponent) == 0x5C0",
    ):
        assert token in build_ai_header, token

    cmake = (PROJECT_ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    assert re.search(r"^    pc$", cmake, re.MULTILINE) is not None
    assert "add_library(aoe2_pc_promoted STATIC ${PC_PROMOTED_SOURCES})" in cmake
    assert "add_executable(aoe2_pc_ai_object_identity_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_ai_object_identity_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_ai_object_identity_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_ai_object_identity_tests COMMAND "
        "aoe2_pc_ai_object_identity_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_conai_object_helpers_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_conai_object_helpers_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_conai_object_helpers_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_conai_object_helpers_tests COMMAND "
        "aoe2_pc_conai_object_helpers_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_conai_component_serialize_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_conai_component_serialize_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_conai_component_serialize_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_conai_component_serialize_tests COMMAND "
        "aoe2_pc_conai_component_serialize_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_conai_plan_helpers_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_conai_plan_helpers_test)" in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_conai_plan_helpers_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_conai_plan_helpers_tests COMMAND "
        "aoe2_pc_conai_plan_helpers_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_conai_query_methods_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_conai_query_methods_test)" in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_conai_query_methods_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_conai_query_methods_tests COMMAND "
        "aoe2_pc_conai_query_methods_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_conai_plan_loader_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_conai_plan_loader_test)" in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_conai_plan_loader_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_conai_plan_loader_tests COMMAND "
        "aoe2_pc_conai_plan_loader_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_conai_position_lookup_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_conai_position_lookup_test)" in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_conai_position_lookup_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_conai_position_lookup_tests COMMAND "
        "aoe2_pc_conai_position_lookup_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_build_ai_constructors_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_build_ai_constructors_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_build_ai_constructors_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_build_ai_constructors_tests COMMAND "
        "aoe2_pc_build_ai_constructors_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_sub_list_lifecycle_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_sub_list_lifecycle_test)" in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_sub_list_lifecycle_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_sub_list_lifecycle_tests COMMAND "
        "aoe2_pc_sub_list_lifecycle_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_sub_list_collection_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_sub_list_collection_test)" in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_sub_list_collection_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_sub_list_collection_tests COMMAND "
        "aoe2_pc_sub_list_collection_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_sub_list_targets_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_sub_list_targets_test)" in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_sub_list_targets_test PRIVATE aoe2_pc_promoted)"
        in cmake
    )
    assert (
        "add_test(NAME aoe2_pc_sub_list_targets_tests COMMAND "
        "aoe2_pc_sub_list_targets_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_sub_list_master_notification_test" in cmake
    assert (
        "configure_reconstruction_target("
        "aoe2_pc_sub_list_master_notification_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_sub_list_master_notification_test PRIVATE "
        "aoe2_pc_promoted)"
        in cmake
    )
    assert (
        "add_test(NAME aoe2_pc_sub_list_master_notification_tests COMMAND "
        "aoe2_pc_sub_list_master_notification_test)"
        in cmake
    )
    assert "add_executable(aoe2_pc_sub_list_action_name_accessors_test" in cmake
    assert (
        "configure_reconstruction_target("
        "aoe2_pc_sub_list_action_name_accessors_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_sub_list_action_name_accessors_test PRIVATE "
        "aoe2_pc_promoted)"
        in cmake
    )
    assert (
        "add_test(NAME aoe2_pc_sub_list_action_name_accessors_tests COMMAND "
        "aoe2_pc_sub_list_action_name_accessors_test)"
        in cmake
    )
    assert "add_executable(aoe2_pc_sub_list_target_resolvers_constructors_test" in cmake
    assert (
        "configure_reconstruction_target("
        "aoe2_pc_sub_list_target_resolvers_constructors_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_sub_list_target_resolvers_constructors_test PRIVATE "
        "aoe2_pc_promoted)"
        in cmake
    )
    assert (
        "add_test(NAME aoe2_pc_sub_list_target_resolvers_constructors_tests COMMAND "
        "aoe2_pc_sub_list_target_resolvers_constructors_test)"
        in cmake
    )
    assert "add_executable(aoe2_pc_sub_list_move_wait_selector_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_sub_list_move_wait_selector_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_sub_list_move_wait_selector_test PRIVATE "
        "aoe2_pc_promoted)"
        in cmake
    )
    assert (
        "add_test(NAME aoe2_pc_sub_list_move_wait_selector_tests COMMAND "
        "aoe2_pc_sub_list_move_wait_selector_test)"
        in cmake
    )
    assert "add_executable(aoe2_pc_sub_list_action_setter_test" in cmake
    assert "configure_reconstruction_target(aoe2_pc_sub_list_action_setter_test)" in cmake
    assert (
        "target_link_libraries(aoe2_pc_sub_list_action_setter_test PRIVATE aoe2_pc_promoted)"
        in cmake
    )
    assert (
        "add_test(NAME aoe2_pc_sub_list_action_setter_tests COMMAND "
        "aoe2_pc_sub_list_action_setter_test)"
        in cmake
    )
    assert "add_executable(aoe2_pc_render_test" in cmake
    assert "target_link_libraries(aoe2_pc_render_test PRIVATE aoe2_pc_promoted)" in cmake
    assert "add_test(NAME aoe2_pc_render_tests COMMAND aoe2_pc_render_test)" in cmake
    assert "configure_reconstruction_target(aoe2_pc_render_test)" in cmake
    assert "add_executable(aoe2_pc_loader_test" in cmake
    assert "configure_reconstruction_target(aoe2_pc_loader_test)" in cmake
    assert "target_link_libraries(aoe2_pc_loader_test PRIVATE aoe2_pc_promoted)" in cmake
    assert "add_test(NAME aoe2_pc_loader_tests COMMAND aoe2_pc_loader_test)" in cmake
    assert (
        r'WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/pc-loader-test"'
        in cmake
    )
    assert "add_executable(aoe2_pc_loader_retail_test" in cmake
    assert "configure_reconstruction_target(aoe2_pc_loader_retail_test)" in cmake
    assert (
        "target_link_libraries(aoe2_pc_loader_retail_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake

    assert "add_executable(aoe2_pc_edge_loader_test" in cmake
    assert "configure_reconstruction_target(aoe2_pc_edge_loader_test)" in cmake
    assert (
        "target_link_libraries(aoe2_pc_edge_loader_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_edge_loader_tests COMMAND "
        "aoe2_pc_edge_loader_test)"
    ) in cmake
    assert (
        r'WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/pc-edge-loader-test"'
        in cmake
    )
    assert "add_executable(aoe2_pc_cleanup_test" in cmake
    assert "configure_reconstruction_target(aoe2_pc_cleanup_test)" in cmake
    assert (
        "target_link_libraries(aoe2_pc_cleanup_test PRIVATE aoe2_pc_promoted)"
    ) in cmake
    assert "add_test(NAME aoe2_pc_cleanup_tests COMMAND aoe2_pc_cleanup_test)" in cmake
    assert "add_executable(aoe2_pc_dynamic_slp_test" in cmake
    assert "configure_reconstruction_target(aoe2_pc_dynamic_slp_test)" in cmake
    assert (
        "target_link_libraries(aoe2_pc_dynamic_slp_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_dynamic_slp_tests COMMAND "
        "aoe2_pc_dynamic_slp_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_dynamic_slp_destructor_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_dynamic_slp_destructor_test)"
    ) in cmake
    assert (
        "target_link_libraries(aoe2_pc_dynamic_slp_destructor_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_dynamic_slp_destructor_tests COMMAND "
        "aoe2_pc_dynamic_slp_destructor_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_render_manager_destroy_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_render_manager_destroy_test)"
    ) in cmake
    assert (
        "target_link_libraries(aoe2_pc_render_manager_destroy_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_render_manager_destroy_tests COMMAND "
        "aoe2_pc_render_manager_destroy_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_game_world_accessors_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_game_world_accessors_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_game_world_accessors_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_game_world_accessors_tests COMMAND "
        "aoe2_pc_game_world_accessors_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_shared_base_registry_transition_test" in cmake
    assert (
        "configure_reconstruction_target("
        "aoe2_pc_shared_base_registry_transition_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_shared_base_registry_transition_test "
        "PRIVATE aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_shared_base_registry_transition_tests COMMAND "
        "aoe2_pc_shared_base_registry_transition_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_one_button_tech_tree_command_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_one_button_tech_tree_command_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_one_button_tech_tree_command_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_one_button_tech_tree_command_tests COMMAND "
        "aoe2_pc_one_button_tech_tree_command_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_one_button_tech_tree_state_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_one_button_tech_tree_state_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_one_button_tech_tree_state_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_one_button_tech_tree_state_tests COMMAND "
        "aoe2_pc_one_button_tech_tree_state_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_game_session_performance_test" in cmake
    assert (
        "configure_reconstruction_target(aoe2_pc_game_session_performance_test)"
        in cmake
    )
    assert (
        "target_link_libraries(aoe2_pc_game_session_performance_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_game_session_performance_tests COMMAND "
        "aoe2_pc_game_session_performance_test)"
    ) in cmake
    assert "add_executable(aoe2_pc_memory_helper_test" in cmake
    assert "configure_reconstruction_target(aoe2_pc_memory_helper_test)" in cmake
    assert (
        "target_link_libraries(aoe2_pc_memory_helper_test PRIVATE "
        "aoe2_pc_promoted)"
    ) in cmake
    assert (
        "add_test(NAME aoe2_pc_memory_helper_tests COMMAND "
        "aoe2_pc_memory_helper_test)"
    ) in cmake


def test_windows_build_script_registers_all_pc_validation_gates() -> None:
    script = (PROJECT_ROOT / "tools" / "build_windows.ps1").read_text(
        encoding="utf-8"
    )

    for token in (
        "[switch]$CleanConfigure",
        "[string]$RetailInstallRoot",
        "[switch]$SkipRetailData",
        "'aoe2_pc_render_test'",
        "'aoe2_pc_loader_test'",
        "'aoe2_pc_loader_retail_test'",
        "'aoe2_pc_edge_loader_test'",
        "'aoe2_pc_cleanup_test'",
        "'aoe2_pc_dynamic_slp_test'",
        "'aoe2_pc_dynamic_slp_destructor_test'",
        "'aoe2_pc_memory_helper_test'",
        "'aoe2_pc_render_manager_destroy_test'",
        "'aoe2_pc_game_world_accessors_test'",
        "'aoe2_pc_shared_base_registry_transition_test'",
        "'aoe2_pc_one_button_tech_tree_command_test'",
        "'aoe2_pc_one_button_tech_tree_state_test'",
        "'aoe2_pc_game_session_performance_test'",
        "'aoe2_pc_ai_object_identity_test'",
        "'aoe2_pc_conai_object_helpers_test'",
        "'aoe2_pc_conai_component_serialize_test'",
        "'aoe2_pc_conai_plan_helpers_test'",
        "'aoe2_pc_conai_query_methods_test'",
        "'aoe2_pc_conai_plan_loader_test'",
        "'aoe2_pc_conai_position_lookup_test'",
        "'aoe2_pc_build_ai_constructors_test'",
        "'aoe2_pc_sub_list_lifecycle_test'",
        "'aoe2_pc_sub_list_collection_test'",
        "'aoe2_pc_sub_list_targets_test'",
        "'aoe2_pc_sub_list_master_notification_test'",
        "'aoe2_pc_sub_list_action_name_accessors_test'",
        "'aoe2_pc_sub_list_target_resolvers_constructors_test'",
        "'aoe2_pc_sub_list_move_wait_selector_test'",
        "'aoe2_pc_sub_list_action_setter_test'",
        "^(aoe2_pc_render_tests|aoe2_pc_loader_tests|aoe2_pc_edge_loader_tests|aoe2_pc_cleanup_tests|aoe2_pc_dynamic_slp_tests|aoe2_pc_dynamic_slp_destructor_tests|aoe2_pc_memory_helper_tests|aoe2_pc_render_manager_destroy_tests|aoe2_pc_game_world_accessors_tests|aoe2_pc_shared_base_registry_transition_tests|aoe2_pc_one_button_tech_tree_command_tests|aoe2_pc_one_button_tech_tree_state_tests|aoe2_pc_game_session_performance_tests|aoe2_pc_ai_object_identity_tests|aoe2_pc_conai_object_helpers_tests|aoe2_pc_conai_component_serialize_tests|aoe2_pc_conai_plan_helpers_tests|aoe2_pc_conai_query_methods_tests|aoe2_pc_conai_plan_loader_tests|aoe2_pc_conai_position_lookup_tests|aoe2_pc_build_ai_constructors_tests|aoe2_pc_sub_list_lifecycle_tests|aoe2_pc_sub_list_collection_tests|aoe2_pc_sub_list_targets_tests|aoe2_pc_sub_list_master_notification_tests|aoe2_pc_sub_list_action_name_accessors_tests|aoe2_pc_sub_list_target_resolvers_constructors_tests|aoe2_pc_sub_list_move_wait_selector_tests|aoe2_pc_sub_list_action_setter_tests)$",
        "& $retailTest $RetailInstallRoot",
        "& $edgeTest $RetailInstallRoot",
    ):
        assert token in script, token


def test_python_requirements_cover_the_pc_inventory_dependencies() -> None:
    requirements = {
        line.strip().lower()
        for line in (PROJECT_ROOT / "requirements.txt").read_text(encoding="utf-8").splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    }

    assert "pefile" in requirements
    assert "capstone" in requirements
    assert "pytest" in requirements
