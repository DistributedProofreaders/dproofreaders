<?php
$relPath = "./../../pinc/";
include_once($relPath.'base.inc');
include_once($relPath.'theme.inc');
include_once($relPath.'DPage.inc');
include_once($relPath.'Project.inc');
include_once($relPath.'forum_interface.inc');
include_once($relPath.'codepoint_validator.inc');
include_once($relPath.'page_table.inc');  // page_state_is_a_bad_state()

$projectid = get_projectID_param($_REQUEST, 'projectid');
$image = get_page_image_param($_REQUEST, 'image');
$modify = $_REQUEST['modify'] ?? '';
$cancel = $_POST['cancel'] ?? '';
$prev_text = $_POST['prev_text'] ?? null;
$text_column = $_REQUEST['text_column'] ?? null;
$resolution = $_POST['resolution'] ?? null;

$project = new Project($projectid);

if (!$project->can_be_managed_by_current_user) {
    die(_("You are not authorized to manage this project."));
}

if (!in_array($image, $project->get_page_names_from_db())) {
    die(_("That is not a valid image for the project."));
}

// prevent changes to the project table if it isn't UTF-8
if (!$project->is_utf8) {
    die(_("Project table is not UTF-8."));
}

// If the user hit a cancel button, return them to the starting form
if ($cancel) {
    $modify = '';
}

if (!$resolution) {
    //Find out information about the bad page report
    validate_projectID($projectid);
    $sql = sprintf(
        "SELECT * FROM $projectid WHERE image='%s'",
        DPDatabase::escape($image)
    );
    $result = DPDatabase::query($sql);
    $page = mysqli_fetch_assoc($result);
    $state = $page['state'];
    $b_User = $page['b_user'];
    $b_Code = $page['b_code'];

    $round = get_Round_for_page_state($state);

    // It's a bit messy to have this here,
    // since it reiterates stuff that appears in other files,
    // but this page is kind of messy to begin with.
    // It'll get cleaned up eventually.
    for ($prev_round_num = $round->round_number - 1; $prev_round_num > 0; $prev_round_num--) {
        $r = get_Round_for_round_number($prev_round_num);
        if ($page[$r->user_column_name] != '') {
            $prevtext_column = $r->text_column_name;
            break;
        }
    }
    if ($prev_round_num == 0) {
        $prevtext_column = 'master_text';
        $prev_round_id = "OCR";
    } else {
        $prev_round_id = get_Round_for_round_number($prev_round_num)->id;
    }

    // Is it a bad page report, or are we merely fixing an ordinary page
    $is_a_bad_page = page_state_is_a($state, "page_bad_state");
    if ($is_a_bad_page) {
        $header = _("Bad Page Report");
    } else {
        $header = _("Fix Page");
    }

    $valid_character_pattern = build_character_regex_filter($project->get_valid_codepoints(), "js");
    $header_args = [
        "js_modules" => [
            "$code_url/tools/project_manager/handle_bad_page.js",
        ],
        "js_data" => "
            var validCharRegex = /$valid_character_pattern/u;
        ",
    ];


    //Display form
    output_header($header, NO_STATSBAR, $header_args);

    echo "<h1>$header</h1>";

    echo "<p>";
    echo "<b>" . _("Project") . ":</b> " . html_safe($project->nameofwork) . "<br>";
    echo "<b>" . _("Project ID") . ":</b> {$project->projectid}<br>";
    echo "<b>" . _("Project state") . ":</b> {$project->state}<br>";
    echo "<b>" . _("Page") . ":</b> $image<br>";
    echo "<b>" . _("Page state") . ":</b> $state<br>";
    echo "<b>" . _("View") . "</b>: ";
    $page_browser_url = "../page_browser.php?project=$projectid&imagefile=$image&round_id=$prev_round_id";
    echo "<a href='$page_browser_url&amp;mode=text' target='_new'>" .
        // TRANSLATORS: %s is a round_id
        sprintf(_("%s Text"), get_round_name($prev_round_num)) . "</a>";
    echo " | ";
    echo "<a href='$page_browser_url&amp;mode=image' target='_new'>" .
        _("Image") . "</a>";
    echo "</p>";

    $show_resolution_form = true;
    //Determine if modify is set & if so display the form to either modify the image or text
    if ($modify == "current_text") {
        if ($prev_text == null) {
            $prev_text = $page[$prevtext_column];
            show_text_update_form($projectid, $image, $prev_text, $prevtext_column, $modify);
            $show_resolution_form = false;
        } else {
            Page_modifyText($projectid, $image, $prev_text, $prevtext_column, $pguser);
            echo "<p><b>"._("Update of text from previous round complete!")."</b></p>";
        }
    } elseif ($modify == "round_text") {
        if (!user_is_a_sitemanager()) {
            echo "<p class='error'>" . _("You are not authorized to perform this action.") . "</p>";
        } else {
            if ($prev_text == null) {
                $prev_text = $page[$text_column];
                show_text_update_form($projectid, $image, $prev_text, $text_column, $modify);
                $show_resolution_form = false;
            } else {
                Page_modifyText($projectid, $image, $prev_text, $text_column, $pguser);
                echo "<p><b>"._("Update of text from round complete!")."</b></p>";
            }
        }
    } elseif ($modify == "image") {
        if (!count($_FILES)) {
            show_image_update_form($projectid, $image);
            $show_resolution_form = false;
        } else {
            update_image($projectid, $image);
        }
    }

    if ($show_resolution_form) {
        show_resolution_form($projectid, $image, $state, $round, $is_a_bad_page, $b_User, $b_Code);
    }
} else {
    //Get variables passed from form
    $state = get_enumerated_param($_POST, 'state', null, Rounds::get_page_states());

    //If the PM fixed the problem or stated the report was invalid update the database to reflect
    if (($resolution == "fixed") || ($resolution == "invalid")) {
        $round = get_Round_for_page_state($state);
        Page_eraseBadMark($projectid, $image, $round, $pguser);
    }

    //Redirect the user back to the project detail page.
    header("Location: $code_url/tools/project_manager/page_detail.php?project=$projectid");
}

//----------------------------------------------------------------------------

function get_round_name(int $round_number): string
{
    if ($round_number == 0) {
        return _("OCR");
    }

    $round = get_Round_for_round_number($round_number);
    return $round->id;
}

function show_resolution_form(string $projectid, string $image, string $state, Round $project_round, bool $is_a_bad_page, string $b_user, string $b_code): void
{
    global $code_url, $PAGE_BADNESS_REASONS;

    if ($is_a_bad_page) {
        echo "<h2>" . _("Resolve bad page") . "</h2>";
        echo "<p>" . _("This page has been marked bad by the following user.") . "</p>";

        echo "<p>";
        if (!empty($b_user)) {
            $contact_url = get_url_to_compose_message_to_user($b_user);
            $contact_url = attr_safe($contact_url);
            echo "<b>" . _("User") . ":</b> $b_user ".
                "(<a href='$contact_url'>" . _("Private Message") . "</a>)<br>";
        }

        if (!empty($b_code)) {
            echo "<b>" . _("Reason") . ":</b> " . $PAGE_BADNESS_REASONS[$b_code]["string"] . "<br>";
        }
        echo "</p>";
    }

    echo "<p>" . _("From here you can") . ":</p>";
    echo "<ul>";
    echo "<li><a href='handle_bad_page.php?projectid=$projectid&image=$image&modify=current_text'>"._("Update page text from previous round")."</a></li>";
    if (user_is_a_sitemanager()) {
        echo "<li>" . _("Update page text for round") . ": ";
        echo "<form style='display: inline;' action='handle_bad_page.php' method='post'>";
        echo "<input type='hidden' name='modify' value='round_text'>";
        echo "<input type='hidden' name='projectid' value='$projectid'>";
        echo "<input type='hidden' name='image' value='$image'>";
        echo "<input type='hidden' name='state' value='$state'>";
        echo "<select name='text_column'>";
        echo "<option value='master_text'>" . _("OCR") . "</option>";
        foreach (Rounds::get_all() as $round) {
            echo "<option value='$round->text_column_name'";
            if ($project_round->id == $round->id) {
                echo " SELECTED";
            }
            echo ">$round->id</option>";
        }
        echo "</select>";
        echo "<input type='submit' value='" . attr_safe(_("Submit")) . "'>";
        echo " " . _("(site administrator function)");
        echo "</form>";
        echo "</li>";
    }
    echo "<li><a href='handle_bad_page.php?projectid=$projectid&image=$image&modify=image'>"._("Update page image")."</a></li>";
    if ($is_a_bad_page) {
        echo "<li>" . _("Mark page as") . ":";
        echo "<form action='handle_bad_page.php' method='post'>";
        echo "<input type='hidden' name='projectid' value='$projectid'>";
        echo "<input type='hidden' name='image' value='$image'>";
        echo "<input type='hidden' name='state' value='$state'>";
        echo "<input name='resolution' value='fixed' type='radio'> "._("Fixed")."<br>";
        echo "<input name='resolution' value='invalid' type='radio'> "._("Invalid Report")."<br>";
        echo "<input name='resolution' value='unfixed' checked type='radio'> "._("Not Fixed")."<br>";
        echo "<input type='submit' value='" . attr_safe(_("Submit")) . "'>";
        echo "</form>";
        echo "</li>";
    } else {
        echo "<li><a href='$code_url/tools/project_manager/page_detail.php?project=$projectid'>" . ("Return to page detail") . "</a></li>";
    }
    echo "</ul>";
}

function show_text_update_form(string $projectid, string $image, string $prev_text, string $text_column, string $modify = 'current_text'): void
{
    echo "<h2>" . _("Update page text") . "</h2>";

    // look up the round_id from the $text_column
    $round_id = _("OCR");
    foreach (Rounds::get_all() as $round) {
        if ($round->text_column_name == $text_column) {
            $round_id = $round->id;
        }
    }

    // TRANSLATORS: %s is the round ID
    echo "<p class='warning'>" . sprintf(_("You are updating the text for round <b>%s</b>."), $round_id) . "</p>";

    echo "<div class='nodisp replace_check' id='validator'>";
    render_validator();
    echo "</div>";

    echo "<div id='proofdiv'>";
    if ($modify == 'current_text') {
        // TRANSLATORS: %s is the image name.
        echo sprintf(_("The text area below contains the text from the previous round  (%1\$s) for %2\$s."), $round_id, $image) . "<br>";
        echo _("You may use it as-is, or insert other replacement text for this page:") . "<br>";
    } else {
        // TRANSLATORS: %1$s is the round ID; %2$s is the image name.
        echo sprintf(_("The text area below contains the text from round <b>%1\$s</b> for %2\$s."), $round_id, $image) . "<br>";
    }

    echo "<form action='handle_bad_page.php' method='post'>";
    echo "<input type='hidden' name='modify' value='" . attr_safe($modify) . "'>";
    echo "<input type='hidden' name='projectid' value='" . attr_safe($projectid) . "'>";
    echo "<input type='hidden' name='image' value='" . attr_safe($image) . "'>";
    echo "<input type='hidden' name='text_column' value='" . attr_safe($text_column) . "'>";
    // newline after <textarea> needed to prevent the text box from eating the first blank line
    echo "<textarea name='prev_text' id='text_data' cols=70 rows=10>\n";
    echo html_safe($prev_text);
    echo "</textarea><br><br>";

    // TRANSLATORS: %s is the round ID
    echo "<input type='submit' id='update_text' value='" . attr_safe(sprintf(_("Update %s Text"), $round_id)) . "'> ";

    echo "<button type='submit' name='cancel' value='cancel'>" . _("Cancel") . "</button>";
    echo "</form>";
    echo "</div>";
}

function show_image_update_form(string $projectid, string $image): void
{
    echo "<h2>" . _("Update page image") . "</h2>";

    echo "<form enctype='multipart/form-data' action='handle_bad_page.php' method='post'>";
    echo "<input type='hidden' name='modify' value='image'>";
    echo "<input type='hidden' name='projectid' value='$projectid'>";
    echo "<input type='hidden' name='image' value='$image'>";
    // TRANSLATORS: %s is the image name.
    echo sprintf(_("Select an image to upload and replace %s with:"), $image) . "<br>";
    echo "<input type='file' name='image_upload' size=30><br><br>";
    echo "<input type='submit' value='" . attr_safe(_("Update Original Image")) . "'> ";
    echo "<button type='submit' name='cancel' value='cancel'>" . _("Cancel") . "</button>";
    echo "</form>";
}

function update_image(string $projectid, string $image): void
{
    global $projects_dir;

    $error = $_FILES['image_upload']['error'];
    if ($error != UPLOAD_ERR_OK) {
        echo "<p class='error'>" . get_upload_err_msg($error) . "</p>";
        show_image_update_form($projectid, $image);
        exit;
    }

    $org_image_ext = substr($image, -4);
    $tmp_image_ext = substr($_FILES['image_upload']['name'], -4);

    if ($tmp_image_ext == ".png" || $tmp_image_ext == ".jpg") {
        if ($tmp_image_ext == $org_image_ext) {
            $tmp_file = $_FILES['image_upload']['tmp_name'];
            $checker = new ImageUtils();
            [$status, $message] = $checker->validate_integrity($tmp_file, pathinfo($image, PATHINFO_EXTENSION));
            if ($status == ImageUtils::IMAGE_CORRUPT) {
                echo "<p class='error'>" . _("Image NOT updated.<br>") . html_safe($message) . "</p>";
                show_image_update_form($projectid, $image);
                exit;
            }
            if ($status == ImageUtils::IMAGE_WARNING) {
                echo "<p class='warning'>" . html_safe($message) . "</p>";
            }
            copy($tmp_file, "$projects_dir/$projectid/$image") or die("Could not upload new image!");
            echo "<p><b>" . sprintf(_("Update of Original Image %s Complete!"), $image) . "</b></p>";
        } else {
            echo "<p class='error'>"._("Image NOT updated.<br>");
            echo sprintf(
                _("The uploaded file type (%1\$s) does not match the original file type (%2\$s)."),
                $tmp_image_ext,
                $org_image_ext
            ) . "</p>";
            echo "<p>" . sprintf(
                _("Click <a href='%s'>here</a> to return."),
                "handle_bad_page.php?projectid=$projectid&image=$image&modify=image"
            ) . "</p>";
            exit;
        }
    } else {
        echo "<p class='error'>"._("The uploaded file must be a PNG or JPG file!") . "</p>";
        echo "<p>". sprintf(
            _("Click <a href='%s'>here</a> to return."),
            "handle_bad_page.php?projectid=$projectid&image=$image&modify=image"
        ) . "</p>";
        exit;
    }
}
