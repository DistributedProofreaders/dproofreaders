<?php
$require_login = false;

$relPath = "./pinc/";
include_once($relPath.'base.inc');
include_once($relPath.'theme.inc');
include_once($relPath.'list_projects.inc');

$x = get_enumerated_param($_GET, 'x', 'g', ['g', 's', 'b']);
$per_page = get_integer_param($_GET, 'per_page', 50, 1, 100);
$offset = get_integer_param($_GET, 'offset', 0, 0, null);

switch ($x) {
    case "g":
        $type = "gold";
        $title = _("Completed Gold E-Texts");
        $info = [
            _("Below is the list of Gold e-texts that have been produced on this site. Gold e-texts are books that have passed through all phases of proofreading, formatting, and post-processing. They have been submitted to Project Gutenberg and are now available for your enjoyment and download."),
            _("These e-texts are the product of hundreds of hours of labor donated by all of our volunteers. The list is sorted with the most recently submitted e-texts at the top. Enjoy!!"),
        ];
        $rss_content = "posted";
        break;

    case "s":
        $type = "silver";
        $title = _("In Progress Silver E-Texts");
        $group_clause = "";
        $info = [
            _("Below is the list of Silver e-texts that have almost completed processing on our site. Silver e-texts are books that have passed through all phases of proofreading and formatting and are now in the post-processing phase. Post-processing is the final assembly stage in which one volunteer performs a series of checks for consistency and correctness before the e-book is submitted to Project Gutenberg for your enjoyment and download."),
            _("These e-texts are the product of hundreds of hours of labor donated by our volunteers, and are in one of our post-processing states. The list is sorted by date, with the most recent to have changed state sorted to the top. Enjoy!!"),
        ];
        $rss_content = "postprocessing";
        break;

    case "b":
        $type = "bronze";
        $title = _("Now Proofreading Bronze E-Texts");
        $group_clause = "";
        $info = [
            _("Below is the list of Bronze e-texts that are currently available for proofreading on this site. Bronze e-texts are those that our volunteers are now proofreading or formatting. After going through three proofreading and two formatting rounds, the e-text then goes to an experienced volunteer for final assembly (post-processing), after which the e-text is submitted to Project Gutenberg for your enjoyment and download."),
            _("Some of these e-texts are just beginning their journeys, others are almost done, and many variations in between. If you would like to help, log in and choose an activity from the navigation bar to see the lists of projects you are eligible to work in."),
            _("The list is sorted by date, with the most recent to have changed state sorted to the top, and all rounds mixed together."),
        ];
        $rss_content = "proofing";
}

// Tell RSS feed readers which RSS feed is connected to this page
$attr_safe_title = attr_safe($title);
$extra_args = [
    "head_data" => "<link rel='alternate' type='application/rss+xml' href='$code_url/feeds/backend.php?content=$rss_content' title='$attr_safe_title' />",
];

output_header($title, NO_STATSBAR, $extra_args);

echo "<h1>$title</h1>";

$listsuffix = "&amp;per_page=$per_page";
$menu = [];
foreach (["g" => _("Gold"), "s" => _("Silver"), "b" => _("Bronze")] as $key => $type_option) {
    if ($x == $key) {
        $menu[] = $type_option;
    } else {
        $menu[] = "<a href='list_etexts.php?x=$key$listsuffix'>$type_option</a>";
    }
}
echo "<p>" .  implode(" | ", $menu) . "</p>";
echo "<div class='star-$type' style='float: left; width: 1.5em;'>★</div>";
echo surround_and_join($info, "<p>", "</p>", "");

echo "<hr class='divider'>";

list_projects($type, "ORDER BY modifieddate desc", "list_etexts.php?x=$x&amp;", $per_page, $offset);
