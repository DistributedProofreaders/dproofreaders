<?php
$relPath = "../pinc/";
include_once($relPath.'base.inc');
include_once($relPath.'project_trans.inc');
include_once($relPath.'slim_header.inc');
include_once($relPath.'metarefresh.inc');
include_once($relPath.'Project.inc');
include_once($relPath.'ProjectTransition.inc');
include_once($relPath.'project_quick_check.inc'); // needed for gate_on_pqc() callable

header("Content-Type: text/html; charset=UTF-8");

// Get Passed parameters to code
$projectid = get_projectID_param($_POST, 'projectid');
$curr_state = get_enumerated_param($_POST, 'curr_state', null, ProjectStates::get_states());
$next_state = get_enumerated_param($_POST, 'next_state', null, array_merge(ProjectStates::get_states(), ['automodify']));
$confirmed = get_enumerated_param($_POST, 'confirmed', null, ['yes'], true);
$return_uri = $_POST['return_uri'] ?? '';

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

$project = new Project($projectid);

if ($project->state != $curr_state) {
    fatal_error(sprintf(_("Your request appears to be out-of-date. The project's current state is now '%s'."), $project->state));
}

$transition = get_transition($curr_state, $next_state);
if (is_null($transition)) {
    fatal_error(_("This transition is not recognized."));
}

if (!$transition->is_valid_for($project, $pguser)) {
    fatal_error(_("You are not permitted to perform this action."));
}

if ($transition->why_disabled($project) == 'SR') {
    $body = _("This function is disabled while the project is in the Smooth Reading Pool.") .
        "<br>" .
        _("If you believe this is an error, please contact db-req for assistance.");

    fatal_error($body);
}

function fatal_error(string $msg): never
{
    global $project, $curr_state, $next_state;

    changestate_output_page_header();

    echo "<pre>\n";
    echo _("You requested:") . "\n";
    echo "    projectid  = $project->projectid (" . html_safe($project->nameofwork) . ")\n";
    echo "    curr_state = " . html_safe($curr_state) . "\n";
    echo "    next_state = " . html_safe($next_state) . "\n";
    echo "</pre>\n";
    echo "<p class='error'>" . html_safe($msg) . "</p>\n";
    exit;
}

// -----------------------------------------------------------------------------

// Collect the reason before asking for final confirmation. The database
// stores it in a TINYTEXT column, so the limit is in bytes.
$extras = [];
$reason = $_POST['deletion_reason'] ?? null;
if ($next_state == PROJ_DELETE && is_string($reason) && strlen($reason) <= 255) {
    $extras['deletion_reason'] = $reason;
}
$ask_for_reason = $next_state == PROJ_DELETE && !isset($extras['deletion_reason']);

if ($ask_for_reason || (!is_null($transition->confirmation_question) && $confirmed != 'yes')) {
    changestate_output_page_header();

    echo "<p><b>" . _("Project ID") . ":</b> $projectid<br>\n";
    echo "<b>" . _("Title") . ":</b> " . html_safe($project->nameofwork) . "<br>\n";
    echo "<b>" . _("Author") . ":</b> " . html_safe($project->authorsname) . "</p>\n";
    echo "<form action='changestate.php' method='POST'>
        <input type='hidden' name='projectid'  value='" . attr_safe($projectid) . "'>
        <input type='hidden' name='curr_state' value='" . attr_safe($curr_state) . "'>
        <input type='hidden' name='next_state' value='" . attr_safe($next_state) . "'>
        <input type='hidden' name='return_uri' value='" . attr_safe($return_uri) . "'>";
    if ($ask_for_reason) {
        if (is_string($reason)) {
            echo "<p class='error'>" . _("The reason for deletion must be at most 255 bytes.") . "</p>";
        }
        $value = is_string($reason) ? $reason : $project->deletion_reason;
        echo "<label>" . _("Reason for Deletion") . " <input type='text' name='deletion_reason' size='60' maxlength='255' value='" . html_safe($value) . "'></label>";
        echo "<p><input type='submit' value='" . attr_safe(_("Continue")) . "'> ";
        echo "<a href='" . attr_safe($return_uri) . "'>" . _("Cancel") . "</a></p>";
    } else {
        if (isset($extras['deletion_reason'])) {
            $value = html_safe($extras['deletion_reason']);
            echo "<p><b>" . _("Reason for Deletion") . ":</b> $value</p>";
            echo "<input type='hidden' name='deletion_reason' value='$value'>";
        }
        echo $transition->confirmation_question . "<br>";
        echo "<input type='hidden' name='confirmed' value='yes'>";
        echo sprintf(
            // TRANSLATORS: %1$s is a button labeled "confirm transition change".
            _("If so, %1\$s, otherwise go back to <a href='%2\$s'>where you were</a>"),
            "<input type='submit' value='" . attr_safe(_("confirm transition change")) . "'>",
            attr_safe($return_uri)
        );
    }
    echo "</form>";
    exit();
}

// At this point, we know that either there's no question associated
// with the transition, or there is and it has been answered yes.

if (!empty($transition->detour)) {
    // Detour (to collect data, etc)
    if (is_callable($transition->detour)) {
        $detour_function = $transition->detour;
        $detour_function($projectid);
        // detour function will either do it's thing and return here,
        // or output content and exit
    } else {
        $title = _("Transferring...");
        $refresh_url = prepare_url($transition->detour);
        metarefresh(2, $refresh_url, $title);
    }
}

// There's no detour, so we can proceed with the actual state-transition.

{
    // -------------------------------------------------------------------------

    $error_msg = $transition->do_state_change($project, $pguser, $extras);

    if ($error_msg == '') {
        $title = _("Action Successful");
        $body = sprintf(_("Your request ('%s') was successful."), $transition->action_name);
    } else {
        fatal_error(
            sprintf(
                _("Something went wrong, and your request ('%s') has probably not been carried out."),
                $transition->action_name
            )
            . "<br>" . _("Error") . ": $error_msg"
        );
    }
}

// Return the user to the screen they were at
// when they requested the state change.
$refresh_url = $return_uri;

metarefresh(2, $refresh_url, $title, $body);

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

function prepare_url(string $url_template): string
{
    global $projectid, $return_uri;

    $url = str_replace('<PROJECTID>', $projectid, $url_template);

    // Pass $return_uri on to the next page, in hopes it can use it.
    $connector = (!str_contains($url, '?') ? '?' : '&');
    $encoded_return_uri = urlencode($return_uri);
    $url .= "{$connector}return_uri=$encoded_return_uri";

    return $url;
}

function changestate_output_page_header(): void
{
    $title = _("Change Project State");
    slim_header($title);
    echo "<h1>$title</h1>";
}
