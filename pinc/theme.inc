<?php
include_once($relPath.'html_page_common.inc');
include_once($relPath.'prefs_options.inc'); // PRIVACY_*
include_once($relPath.'pg.inc');
include_once($relPath.'user_is.inc');
include_once($relPath.'page_tally.inc');
include_once($relPath.'list_projects.inc');
include_once($relPath.'gradual.inc');
include_once($relPath.'forum_interface.inc');
include_once($relPath.'languages.inc');
include_once($relPath.'post_processing.inc'); // count_pp_projects_past_threshold()
include_once($relPath.'faq.inc');
include_once($relPath.'job_log.inc');

/**
 * Emit the opening markup and theme tags, and register a callback
 * to close the page after the caller finishes output.
 * @param HeaderExtraArgs $extra_args
 */
function output_header(string $nameofpage, bool $show_statsbar = false, array $extra_args = []): void
{
    global $code_url;

    $user = User::load_current();

    // Display stats bar on left (1) or right (0)
    $statsbar_align = $user ? $user->u_align : 0;

    // The theme layout consists of:
    // * Two full width headers at the top,
    // * A table with several columns containing sidebars & main body content
    // * A full width footer at the bottom.

    // All our themes begin with the initial markup, logo and navbar, and open a
    // table for further layout.
    $extra_args['js_files'][] = "$code_url/scripts/navbar_menu.js";
    output_html_header($nameofpage, $extra_args, $show_statsbar);
    html_logobar();
    echo "\n<div id='page-container'>\n";
    echo "<div id='page-body-container'>\n";

    if ($show_statsbar) {
        if ($statsbar_align == 1) {
            // If we're displaying the stats bar on the left, then emit:
            // * A 25% width column with the stats bar in it
            // * A 1% column with the rounded corner
            // * A 74% width column for the main page content, and return.
            echo "<div id='statsbar' class='left-statsbar'>\n";
            html_statsbar();
            echo "</div>\n";
            echo "<div id='rounded-corner' class='left-statsbar'></div>\n";
            echo "<div id='content-container' class='left-statsbar'>\n";
        } else {
            // If the stats bar is on the right then emit:
            // * A 74% width column for the main page content, and return.
            echo "<div id='content-container' class='right-statsbar'>\n";
        }
    } else {
        // If we've displaying no stats bar then emit:
        // * A 100% width column for the main page content, and return.
        echo "<div id='content-container'>\n";
    }

    // Call output_footer when the main page content has been emitted so we can
    // close the table and emit the footer.
    register_shutdown_function(output_footer(...), $show_statsbar);
}

function output_footer(bool $show_statsbar = true): void
{
    global $code_url, $PAGE_START_TIME;

    $user = User::load_current();
    // Display stats bar on left (1) or right (0)
    $statsbar_align = $user ? $user->u_align : 0;

    // The main page content has been emitted so close the main page content column.
    echo "</div>\n";
    if ($show_statsbar && $statsbar_align == 0) {
        // If we're displaying the the stats bar on the right, then emit:
        // * A 13px column with the rounded corner
        // * A 25% width column with the stats bar in it
        echo "<div id='rounded-corner' class='right-statsbar'></div>\n";
        echo "<div id='statsbar'>\n";
        html_statsbar();
        echo "</div>\n";
    }
    // Finally close the table, and emit the footer.
    echo "</div></div>\n";

    // Now the page footer
    $totaltime = microtime(true) - $PAGE_START_TIME;

    //Bottom Copyright Text
    echo "\n<div id='footer'>\n";
    echo "<p>\n";
    echo "<small>\n";

    echo "&copy;" . html_safe(SiteConfig::get()->site_name);

    echo "<span id='buildtime'>";
    echo " &middot; ";
    echo sprintf(_("Page built at %s in %0.3fs"), date("Y-m-d H:i T"), $totaltime);
    echo "</span>";

    echo " &middot; ";
    echo "<a href='$code_url/credits.php'>";
    echo _("Credits");
    echo "</a>";

    echo " &middot; ";
    echo "<a href='$code_url/tasks.php'>";
    echo _("Report a Bug");
    echo "</a>";

    echo "</small>\n";
    echo "</p>\n";
    echo "</div>\n";

    output_html_footer();
}

function html_logobar(): void
{
    global $code_url;

    echo "\n<div id='header'>\n";

    echo "<div id='logo'>\n";
    echo "<a href='$code_url'>\n";
    echo "<img id='logo-img' src='$code_url/graphics/dp-logo.svg' alt='" . attr_safe(SiteConfig::get()->site_name) . "'>\n";
    echo "</a>\n";
    echo "</div>\n"; // logo

    echo "<div id='logo-right'>";
    $user = User::load_current();
    if (!$user) {
        // show number of books posted to PG
        // (takes into account that some books are processed as several projects)
        echo "<div id='titles-preserved'>\n";
        echo "<span id='x-preserved'>";
        echo sprintf(
            _('%s titles preserved for the world!'),
            number_format(total_completed_projects())
        );
        echo "</span>\n";
        echo "<span id='month-preserved-summary'>";
        show_completed_projects(true);
        echo "</span>";
        echo "</div>\n";
    } else {
        $icon_links = [];
        if (get_url_for_forum()) {
            $icon_links[] = [
                "name" => _("Inbox"),
                "class" => "fas fa-envelope fa-2x",
                "url" => get_url_for_inbox(),
            ];

            $icon_links[] = [
                "name" => _("Forums"),
                "class" => "fas fa-comments fa-2x",
                "url" => get_url_for_forum(),
            ];
        }
        if (SiteConfig::get()->wiki_url) {
            $icon_links[] = [
                "name" => _("Wiki"),
                "class" => "fas fa-scroll fa-2x",
                "url" => SiteConfig::get()->wiki_url,
            ];
        }
        if (SiteConfig::get()->blog_url) {
            $icon_links[] = [
                "name" => _("Blog"),
                "class" => "fab fa-wordpress fa-2x",
                "url" => SiteConfig::get()->blog_url,
            ];
        }
        $icon_links[] = [
            "name" => _("Help"),
            "class" => "fas fa-question fa-2x",
            "url" => get_faq_url("faq_central.php"),
        ];
        $icon_links[] = [
            "name" => _("Search"),
            "class" => "fas fa-search fa-2x",
            "identifier" => "id='site_search'",
        ];
        $links = [];
        foreach ($icon_links as $data) {
            $name = attr_safe($data["name"]);
            $class = $data["class"];
            // '#' prevents page refresh when selecting 'search'
            $url = $data["url"] ?? "#";
            $identifier = $data["identifier"] ?? "";
            $text = "<div class='icon-menu-item'>";
            $text .= "<a href='$url' aria-label='$name' $identifier>";
            $text .= "<i aria-hidden='true' class='$class' title='$name'></i>";
            if ($data["name"] == _("Inbox")) {
                $numofPMs = get_number_of_unread_messages($user->username);
                if ($numofPMs > 0) {
                    $text .= "<span class='inbox-badge'>$numofPMs</span>";
                }
            }
            $text .= "<br><span class='icon-menu-item-name'>$name</span>";
            $text .= "</a>";
            $text .= "</div>";
            $links[] = $text;
        }

        echo "<div id='icon-menu'>";
        echo join("", $links);
        echo "</div>"; // icon-menu

        echo "<div id='search-menu' class='nodisp'>";
        $placeholder = attr_safe(_("Search..."));
        echo "<form action='$code_url/tools/site_search.php'>";
        echo "<input id='search-menu-input' type='text' placeholder='$placeholder' name='q' autocapitalize='none'>";
        echo "&nbsp;<a href='$code_url/tools/site_search.php'><i aria-hidden='true' class='fas fa-info-circle fa-lg'></i></a>";
        echo "&nbsp;<i aria-hidden='true' class='far fa-window-close fa-lg' id='hide_site_search'></i>";
        echo "</form>";
        echo "</div>"; // search-menu
    }
    echo "</div>"; // logo-right
    echo "</div>\n"; // header

    html_navbar();

    // determine and output any important site-wide messages
    $messages = [];
    $id = 'alertbar';
    if (SiteConfig::get()->testing) {
        $messages[] = _("This is a test site!");
        $id = 'testbar';
    }
    if (SiteConfig::get()->maintenance) {
        $messages[] = "<span class='error'>" . _("Site is in maintenance mode.") . "</span>";
        $id = 'testbar';
    }
    if (SiteConfig::get()->alert_message) {
        $messages[] = SiteConfig::get()->alert_message;
    }
    if (user_is_a_sitemanager()) {
        $failed_jobs = count_job_log_failures(1);
        if ($failed_jobs) {
            $id = 'alertbar';
            $messages[] = sprintf(
                _("%d <a href='%s'>background jobs</a> failed in the past day."),
                $failed_jobs,
                "$code_url/tools/site_admin/show_job_log.php?succeeded=0"
            );
        }
    }

    if ($messages) {
        echo "<div id='$id-outer'>";
        echo "<div id='$id'>";
        echo "<p><span>" . implode(" | ", $messages) . "</span></p>";
        echo "</div>";
        echo "</div>";
    }
}

/**
 * Display the horizontal bar containing links to various important points
 * within the site (and the login form if the user is not logged in).
 */
function html_navbar(): void
{
    global $code_url;

    echo "<div id='navbar-outer'>";
    echo "<div id='navbar'>";

    //Code to display login form if not logged in
    $user = User::load_current();
    if (!$user) {
        $links = [];
        if (SiteConfig::get()->blog_url) {
            $links[] = ['text' => _("Blog"), 'url' => SiteConfig::get()->blog_url];
        }
        if (SiteConfig::get()->wiki_url) {
            $links[] = ['text' => _("Wiki"), 'url' => SiteConfig::get()->wiki_url];
        }
        if (get_url_for_forum()) {
            $links[] = ['text' => _("Forums"), 'url' => get_url_for_forum()];
        }
        $links[] = ['text' => _('Help'), 'url' => get_faq_url("faq_central.php")];
        echo "<span id='navbar-left'>";
        echo headerbar_text_array($links);
        echo "</span>\n";

        echo "<div id='navbar-login'>";

        $login_form = "<form action='$code_url/accounts/login.php' method='post'><div>\n";

        $login_form .= get_csrf_token_form_input();

        // We pass a hidden 'destination' parameter to login.php to indicate
        // where the user should be sent (preferably, where they want to go)
        // after a successful login.
        //
        // If a 'destination' parameter has been passed to the current script,
        // we simply pass that on. Note that the pass-in can happen:
        // -- via the query string of a GET request (after a redirect), or
        // -- via the body of a POST request (after a failed login attempt).
        // We handle both these cases by checking $_REQUEST['destination'].
        //
        // Otherwise (if a destination hasn't been passed in), we use the URI
        // of the current request, so that after logging in, they are returned
        // to (the "logged-in" version of) the page that's currently being built.
        //
        $destination = $_REQUEST["destination"] ?? $_SERVER["REQUEST_URI"];

        $login_form .= "<input type='hidden' name='destination' value='" . attr_safe($destination) . "'>";

        // login link text
        $login_form .= "<label for='loginform-userNM'>" . _("Username") . ":</label> ";
        $login_form .= "<input type='text' id='loginform-userNM' name='userNM' style='width: 7em;' autocapitalize='none' required>&nbsp;";
        $login_form .= "<label for='loginform-userPW'>" . _("Password") . ":</label> ";
        $login_form .= "<input type='password' id='loginform-userPW' name='userPW' style='width: 7em;' required>&nbsp;";
        $login_form .= "<input type='submit' value='" . _("Sign In") ."'>";
        $login_form .= "</div></form>";

        $links = [];
        $links[] = ['text' => $login_form];
        $links[] = ['text' => _('Register'), 'url' => "accounts/addproofer.php"];
        echo headerbar_text_array($links);
        echo "</div>\n";
    } else {
        //Code to display if the user is logged in

        // left side
        echo "<span id='navbar-left'>";

        $links = [];
        $links[] = ['text' => _("Activity Hub"), 'url' => "activity_hub.php"];

        // We create 2 different ways of showing the activities, one with them
        // all visible in one string and one with with them collapsed behind a menu.
        // We show/hide them based on the user's navbar_activity_menu preference.
        //   0 - always collapse
        //   1 - automatically collapse
        //   2 - never collapse
        // Furthermore, in auto mode never collapse the menu for new users or
        // users with fewer than 4 activities.
        $activity_links = get_activity_links();

        $is_new_user = get_pages_proofed_maybe_simulated() < 100;

        // Calculate style-level CSS that will override the classes
        // 2 - never collapse
        if ($user->navbar_activity_menu == 2) {
            $string_style = "style='display: inline;'";
            $menu_style = "style='display: none;'";
        }
        // 0 - always collapse
        elseif ($user->navbar_activity_menu == 0) {
            $string_style = "style='display: none;'";
            $menu_style = "style='display: inline;'";
        }
        // 1 - auto collapse
        else {
            $string_style = "";
            $menu_style = "";

            // don't collapse for new users in auto mode
            if ($is_new_user || count($activity_links) <= 3) {
                $string_style = "style='display: inline;'";
                $menu_style = "style='display: none;'";
            }
        }

        // non-collapsed
        $activities_string = "<div id='my-activities-string' $string_style>[ ";
        if ($is_new_user) {
            $activities_string .= "<span class='text'>" . _("My Activities") . ": </span>";
        }
        $activities_string .= headerbar_text_array($activity_links);
        $activities_string .= " ]</div>";

        // collapsed
        $activities_string .= "<div id='my-activities-menu' $menu_style>";
        $activities_string .= headerbar_menu(_("My Activities"), [['text' => headerbar_text_array($activity_links)]]);
        $activities_string .= "</div>";

        $links[] = ['text' => $activities_string];

        $links[] = ['text' => _("My Projects"), 'url' => "tools/proofers/my_projects.php"];
        $links[] = ['text' => _("My Suggestions"), 'url' => "tools/proofers/my_suggestions.php"];

        $links[] = ['text' => _("Project Search"), 'url' => "tools/search.php"];

        echo headerbar_text_array($links);

        echo "</span>";

        // right side
        // white-space: nowrap is required to have the right side shift
        // under the left side if the window isn't large enough to have both
        // on the same line.
        echo "<span id='navbar-right'>";
        $links = [];
        $links[] = ['text' => _("Stats"), 'url' => "stats/index.php"];

        echo headerbar_text_array($links);
        echo "  &#183; ";

        $account_links = [
            ['text' => _("Profile"), 'url' => "stats/members/mdetail.php?id=" . $user->u_id],
            ['text' => _("Preferences"), 'url' => "userprefs.php"],
            ['text' => _("Log Out"), 'url' => "accounts/logout.php"],
        ];

        echo headerbar_menu($user->username, $account_links, true);

        echo "</span>";
    }

    echo "</div>\n";
    echo "</div>\n";
}

/** @param array{text: string, url?: string}[] $links */
function headerbar_menu(string $menu_title, array $links, bool $align_right = false): string
{
    $menu_style = "";
    $menu_contents_style = "";
    if ($align_right) {
        $menu_style = "style='padding-right: 0.5em;'";
        $menu_contents_style = "style='right: 0;'";
    }

    $output = [
        "<div class='menu' $menu_style>",
        "<div class='menu-selector'>",
        "<i class='menu-icon fas fa-caret-right'></i>",
        " " . html_safe($menu_title),
        "</div>",
        "<div class='menu-contents invisible transparent' $menu_contents_style>",
    ];
    foreach (resolve_headerbar_entries($links) as $entry) {
        $output[] = "<div class='menu-item'>$entry</div>";
    }
    $output[] = "</div>"; // menu-contents
    $output[] = "</div>"; // menu
    return join("", $output);
}

/**
 * Resolve navbar entries to full links or current page
 *
 * Each $entry is an associative array containing either:
 * - 'text' - text to display as-is without changes, can include HTML
 * - 'url' and 'text' - a link using 'text' as the label
 *
 * Either one can also have a 'title' as well that will be placed in a title
 * attribute on the <a> or <span> tag. The function also determines if the
 * current page is one of the urls and if so it doesn't create the link but
 * instead wraps the text in a span.currentpage tag.
 * @param array{text: string, title?: string, target?: string, url?: string}[] $entries
 * @return string[]
 */
function resolve_headerbar_entries(array $entries): array
{
    global $code_url;

    $output_entries = [];

    foreach ($entries as $entry) {
        $text = $entry['text'];
        $title = $entry['title'] ?? '';
        $target = $entry['target'] ?? null;

        if (!empty($entry['url'])) {
            // ensure we have a full url, if not prefix the $code_url
            $url = $entry['url'];
            if (!str_starts_with($url, "http")) {
                $url = "$code_url/$url";
            }

            // within the label, change any blanks to non-breaking spaces
            // so that the label doesn't break there
            $text = str_replace(' ', '&nbsp;', $text);

            // set the title if specified
            $title_attr = '';
            if ($title) {
                $title_attr = " title='" . attr_safe($title) . "'";
            }

            // set the target if specified
            $target_attr = '';
            if ($target) {
                $target_attr = " target='$target'";
            }

            // if we're on the current page, create a span
            if (is_url_for_current_page($url)) {
                $entry_string = "<span class='currentpage'$title_attr>$text</span>";
            }
            // if we're not, create a link
            else {
                $url = attr_safe($url);
                $entry_string = "<a href='$url'$title_attr$target_attr>$text</a>";
            }
        } elseif (!empty($title)) {
            $entry_string = "<span title='" . attr_safe($title) . "'>$text</span>";
        } else {
            $entry_string = $text;
        }

        $output_entries[] = $entry_string;
    }
    return $output_entries;
}

/**
 * Outputs entries in the navbar contained within $entries.
 *
 * See resolve_headerbar_entries() for $entries format.
 * @param array{text: string, title?: string, target?: string, url?: string}[] $entries
 */
function headerbar_text_array(array $entries): string
{
    // set the divider
    // &#183; == &middot; == middle-dot
    $divider = " &#183; ";

    return implode($divider, resolve_headerbar_entries($entries));
}

function html_statsbar(): void
{
    global $code_url, $PG_home_url;
    maybe_show_language_selector();

    // SITE-SPECIFIC
    // Display the donation icon and link to donate.
    //
    // It was decided that, at pgdp.net, we would show the donation block
    // only on the front page and the Activity Hub.
    // It's somewhat kludgey to effect that here -- a better design
    // would express that in the respective calls to output_header() --
    // but this approach has a much lower impact (code diff),
    // and its drawbacks probably won't bite us.
    if (str_ends_with($_SERVER['SCRIPT_NAME'], "/index.php") ||
        str_ends_with($_SERVER['SCRIPT_NAME'], "/activity_hub.php")) {
        show_donation_stuff();
        show_social_media_links();
    }

    // For logged-in users, show links to key help documents:
    $user = User::load_current();
    if ($user) {
        show_key_help_links();
        echo "<hr class='divider'>\n";
    }

    // Show statistics that are pertinent to the particular request.
    // (i.e., to the main content of the page).

    // The tally_name may be unspecified, or a tally name.
    $valid_tally_names = array_keys(get_page_tally_names());
    $tally_name = get_enumerated_param($_REQUEST, 'tally_name', null, $valid_tally_names, true);

    // If tally_name is unspecfied, try to see if round_id is set.
    if (!isset($tally_name)) {
        $round = get_round_param($_REQUEST, 'round_id', null, true);
        $tally_name = $round->id ?? null;
    }

    if (!isset($tally_name)) {
        if (str_contains($_SERVER['PHP_SELF'], 'activity_hub.php')) {
            show_birthdays();
        }

        if (str_contains($_SERVER['PHP_SELF'], 'index.php')) {
            // Show project listings to anyone, signed in or not, front page only
            // Show the 7 most recently completed, tersely
            echo "<div id='completed-titles'>\n";
            echo "<h2>" . _("Recently Completed Titles") . "</h2>\n";
            list_projects_tersely("gold", "ORDER BY modifieddate DESC", "LIMIT 7");

            // Show "More..." link
            echo "<p class='more-link'>";
            echo "<a href='$code_url/list_etexts.php?x=g&amp;sort=5'>";
            echo _("More Completed Titles...") . "</a></p>";

            echo "</div>";

            // Show 3 (random) of the 10 most recently arrived (most recent P1)
            echo "<div id='recent-titles'>";
            echo "<h2>" . _("Recently Begun") . "</h2>\n";
            $limit_phrase = "LIMIT 3 OFFSET " . rand(0, 7);
            list_projects_tersely("bronze", "ORDER BY modifieddate DESC", $limit_phrase);

            // Show "More..." link
            echo "<p class='more-link'>";
            echo "<a href='$code_url/list_etexts.php?x=b&amp;sort=5'>";
            echo _("More Recently Begun Titles...") . "</a></p>";

            echo "</div>";
        }

        // Only show completed projects list to signed in users, to
        // keep front page uncluttered for visitors.
        if ($user) {
            echo "<div id='completed-projects'>\n";
            show_completed_projects();
            echo "</div>\n";
        }
    } else {
        show_tally_specific_stats($tally_name);
    }

    if ($user) {
        // requestor is a logged-in user.
        echo "<hr class='divider'>\n";
        show_user_teams();
    }

    // SITE-SPECIFIC
    echo "<hr>";
    echo "<h2 id='about-dp'>" . _("About DP") . "</h2>";

    echo "<p class='center-align'>";
    echo "<a href='https://www.pgdp.net/wiki/DP_Official_Documentation:General/Code_of_Conduct'>" . _("Code of Conduct") . "</a>";
    echo " &middot; ";
    echo "<a href='https://www.pgdp.net/wiki/DP_Official_Documentation:General/Privacy_policy'>" . _("Privacy Policy") . "</a>";
    echo "</p>";

    echo "<h3>" . _("Mission") . "</h3>";
    echo "<p>";
    echo sprintf(_("Distributed Proofreaders is dedicated to the preservation of written works that are in the Public Domain in the United States by converting them into high-quality, freely available digital transcriptions. This is accomplished through the efforts of a supportive community of volunteers. Distributed Proofreaders follows the principles of the <a href='%s'>American Library Association Freedom to Read statement</a>."), "http://www.ala.org/advocacy/intfreedom/freedomreadstatement");
    echo "</p>";

    //Display the history section if user is not logged in
    if (!$user) {
        echo "<h3>" . _("History") . "</h3>";
        echo "<p>";
        echo sprintf(_("Distributed Proofreaders was founded in 2000 by Charles Franks to support the digitization of Public Domain books. Originally conceived to assist <a href='%s'>Project Gutenberg</a> (PG), Distributed Proofreaders (DP) is now the main source of PG e-books. In 2002, Distributed Proofreaders became an official PG site. In May 2006, Distributed Proofreaders became a separate legal entity and continues to maintain a strong relationship with PG."), $PG_home_url);
        echo "</p>";
    }
}

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

function maybe_show_language_selector(): void
{
    global $code_url;

    // if user is logged in, return instead of showing the drop-down
    if (User::is_logged_in()) {
        return;
    }

    $options = get_locale_translation_selection_options();
    if (count($options) <= 1) {
        return;
    }

    $intlang = get_desired_language();
    echo "<form id='langform' action='$code_url/tools/setlangcookie.php' method='POST'>";
    echo "<div>\n";
    echo "<label for='langform-lang'>" . _("Set language") . ": </label>";
    echo "<select id='langform-lang' name='lang'>\n";
    echo "<option value=''>" . _("Browser default") . "</option>";
    foreach ($options as $locale => $label) {
        echo "<option value='$locale'".(($locale == $intlang) ? " selected" : "").">$label</option>\n";
    }
    echo "</select>\n";
    $safe_current_url = attr_safe($_SERVER["REQUEST_URI"]);
    echo "<input type='hidden' name='returnto' value='$safe_current_url'>\n";
    echo "</div>\n";
    echo "</form>\n";
    echo "<hr>\n";
}

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

/**
 * Return a list of round/stage links for the user
 *
 * The returned links are in a format usable by headerbar_text_array()
 * @return array{url: string, text: string, title: string}[]
 */
function get_activity_links(): array
{
    global $ELR_round;

    $user = User::load_current();

    if (!$user) {
        return [];
    }
    // Should show links to stages that are accessible to people
    // that aren't logged in? (i.e., SR)?

    $links = [];

    if (user_is_PM()) {
        $links[] = ['url' => "tools/project_manager/projectmgr.php", 'text' => pgettext('project manager', 'PM'), 'title' => _('Manage Projects')];
    }

    // Get all stages the user has access to
    $stages_user_can_see = get_stages_user_can_work_in($user->username);

    // Always allow users to see the ELR
    $stages_user_can_see[$ELR_round->id] = $ELR_round;

    // we still need to loop through all stages to output them in order
    foreach (Stages::get_all() as $stage) {
        if (isset($stages_user_can_see[$stage->id])) {
            $text = $stage->id;

            // for PPers, get the number of their projects requiring attention
            if ($stage->id == "PP") {
                $total = count_pp_projects_past_threshold($user->username);
                if ($total) {
                    $text .= " ($total)";
                }
            }
            $links[] = ['url' => $stage->relative_url, 'text' => $text, 'title' => $stage->name];
        }
    }

    if (user_is_a_sitemanager()) {
        $links[] = [
            'url' => "tools/site_admin/index.php",
            // TRANSLATORS: SA is an abbreviation for Site Administrator
            'text' => _("SA"),
            'title' => _("Administer Site"),
        ];
    }

    return $links;
}

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

function show_tally_specific_stats(string $tally_name): void
{
    global $code_url;

    // Put the whole thing in a div, just so we can put a box around it.
    echo "<div id='tally-stats'>\n";
    echo "<p id='server-time'>" . _("Server Time") . ": " . date("H:i") . "</p>\n";

    // Show the site statistics

    $site_stats = get_site_page_tally_summary($tally_name);

    echo "<h2>" . sprintf(_("%s Site Statistics"), html_safe($tally_name)) . "</h2>\n";

    echo "<table style='width: 100%;'>";
    echo "<tr>";
    echo "<th></th>";
    echo "<th class='center-align'>" . _("Goal") . "</th>";
    echo "<th class='center-align'>" . _("Total") . "</th>";
    echo "<th class='center-align'>" . _("Progress") . "</th>";
    echo "</tr>";
    show_tally_vs_goal(_("Today"), $site_stats->curr_day_goal, $site_stats->curr_day_actual);
    show_tally_vs_goal(_("Yesterday"), $site_stats->prev_day_goal, $site_stats->prev_day_actual);
    show_tally_vs_goal(icu_date("MMMM"), $site_stats->curr_month_goal, $site_stats->curr_month_actual);
    echo "</table>";

    // Number of users
    echo "<p>\n";
    $res = DPDatabase::query("SELECT COUNT(*) FROM users");
    [$num_users] = mysqli_fetch_row($res);
    echo sprintf(_('%s users'), number_format($num_users)), "<br>\n";

    $tallyboard = new TallyBoard($tally_name, 'U');
    $num_positive_users = $tallyboard->get_num_holders_with_positive_tally();
    echo
        sprintf(
            _('%1$s users with at least one %2$s page'),
            number_format($num_positive_users),
            html_safe($tally_name)
        ),
    "\n";

    // ---------------------------------------------------------------------

    $user = User::load_current();
    if ($user) {
        // The requestor is a logged-in user.
        // Show the user's personal statistics

        $current_tally = $tallyboard->get_current_tally($user->u_id);
        $current_rank = $tallyboard->get_rank($user->u_id);

        //get rank
        $round = get_Round_for_round_id($tally_name);
        if ($round) {
            $rankname = $round->get_honorific_for_page_tally($current_tally);
        } else {
            $rankname = _('[unknown]');
        }

        // get yesterday's and today's page count
        $snapshot_info = $tallyboard->get_info_from_latest_snapshot($user->u_id);
        $yesterday_page_delta = $snapshot_info['tally_delta'];
        $today_page_delta = $current_tally - $snapshot_info['tally_value'];

        $valid_tally_names = array_keys(get_page_tally_names());
        $site_total = 0;
        foreach ($valid_tally_names as $tally_name_temp) {
            $round_tallyboard = new TallyBoard($tally_name_temp, 'U');
            $site_total += $round_tallyboard->get_current_tally($user->u_id);
        }

        echo "<h2>" . _("Personal Statistics") . "</h2>\n";
        echo "<p>\n";
        echo _("Your total site pages") . ": " . number_format($site_total) . "<br>\n";
        echo "<br>";
        echo sprintf(_("%s Pages Yesterday"), html_safe($tally_name)) . ": ";
        echo number_format($yesterday_page_delta)."<br>\n";
        echo sprintf(_("%s Pages Today"), html_safe($tally_name)) . ": ";
        echo number_format($today_page_delta)."<br>\n";
        echo sprintf(_("%s Pages Total"), html_safe($tally_name)) . ": ";
        echo number_format($current_tally)."<br>\n";
        echo sprintf(_("%s Current Position"), html_safe($tally_name)) . ": ";
        echo number_format($current_rank)."<br>\n";
        echo sprintf(_("%s Current Rank"), html_safe($tally_name)) . ": ";
        echo "$rankname<br>\n";
        echo "</p>\n";
        echo "<p class='more-link'><a href='$code_url/stats/members/mdetail.php?id=".$user->u_id."&amp;tally_name=".attr_safe($tally_name)."'>" . html_safe($tally_name) . " " .  _("Details...") . "</a></p>\n";

        // -------------------------------------------------------------
        //Show the Neighbor table if the user has requested so
        if ($user->u_neigh) {
            echo "<h2>" . sprintf(_("Your %s Neighborhood"), html_safe($tally_name)) . "</h2>\n";
            echo "<p>\n";

            $neighbors =
                user_get_page_tally_neighborhood(
                    $tally_name,
                    $user,
                    $user->u_neigh
                );
            foreach ($neighbors as $rel_posn => $neighbor) {
                if ($rel_posn == 0) {
                    echo "<span class='this-user'>";
                }
                echo $neighbor->current_page_tally_rank, ".) ";
                echo($neighbor->is_anonymized ? _('Anonymous') : $neighbor->username), " - ";
                echo number_format($neighbor->current_page_tally);
                if ($rel_posn == 0) {
                    echo "</span>";
                }
                echo "<br>\n";
            }

            echo "</p>\n";
        }
    }

    echo "</div>";
}

function show_tally_vs_goal(string $label, ?int $goal, int $actual): void
{
    $goal = $goal == null ? 0 : $goal;

    // If there's no goal, just return rather than divide by zero
    if (! $goal) {
        return;
    }

    $percent = $actual == 0 ? 0 : $actual / $goal * 100;
    echo "<tr>";
    echo "<th>$label</th>";
    echo "<td class='center-align'>" . number_format($goal) . "</td>";
    echo "<td class='center-align'>" . number_format($actual) . "</td>";
    echo "<td class='center-align'>" . sprintf("%d%%", $percent) . "</td>";
    echo "</tr>";
}

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

function show_user_teams(): void
{
    global $code_url;

    $user = User::load_current();

    echo "<div id='teams-nav'>\n";
    echo "<h2>" .  _("Your Teams") . "</h2>\n";
    echo "<ul>\n";
    $user_teams = $user->load_teams();
    if ($user_teams) {
        $sql = sprintf(
            "
            SELECT id, teamname
            FROM user_teams
            WHERE id IN (%s)
            ORDER BY teamname
            ",
            implode(",", $user_teams)
        );
        $result = DPDatabase::query($sql);
        while ([$tid, $teamname] = mysqli_fetch_row($result)) {
            echo "<li>";
            echo "<a href='$code_url/stats/teams/tdetail.php?tid=$tid'>" . html_safe($teamname) . "</a>";
            echo "</li>\n";
        }
    }
    echo "</ul>\n";
    echo "<p class='more-link'>";
    echo "<a href='$code_url/stats/teams/tlist.php'>"._("View all teams...")."</a>";
    echo "</p>\n";
    echo "</div>\n";
    echo "\n";
}

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

function show_birthdays(): void
{
    $seconds_in_month = 30 * 24 * 60 * 60;

    // Only show birthdays for members who have been active in the past
    // $months_since_last_activity months.
    $months_since_last_activity = 6;

    // To ensure this query returns consistent results within a day, we use
    // midnight server time as our reference point.
    $timestamp_at_midnight = mktime(0, 0, 0);
    $oldest_activity = $timestamp_at_midnight -
            ($months_since_last_activity * $seconds_in_month);

    // We exclude users whose privacy preference is set to anonymous.
    // Birthdays are only shown on the activity hub which requires a login
    // so users with a privacy preference of 'private' are ok to be included.
    $sql = sprintf(
        "
        SELECT username, date_created
        FROM users
        WHERE
            FROM_UNIXTIME(date_created, '%%m-%%d') = '%s'
            AND t_last_activity > %s
            AND date_created < %s
            AND u_privacy != %d
        ORDER BY date_created ASC
        ",
        date("m-d"),
        $oldest_activity,
        $timestamp_at_midnight,
        PRIVACY_ANONYMOUS
    );
    $result = DPDatabase::query($sql);

    if (mysqli_num_rows($result) == 0) {
        return;
    }

    echo "<div id='birthdays'>\n";
    echo "<h2>" . sprintf(_("Today's %s Birthdays"), SiteConfig::get()->site_abbreviation) . "</h2>\n";

    echo "<ul>";

    $today = getdate(time());
    while ([$username, $date_created] = mysqli_fetch_row($result)) {
        $user_date = getdate($date_created);
        $years = $today['year'] - $user_date['year'];

        echo "<li>$username ($years)</li>";
    }

    echo "</ul></div><hr class='divider'>\n";
}


// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

function show_completed_projects(bool $terse = false): void
{
    global $code_url;

    if ($terse) {
        echo "\n<br>\n";
        $num_months = 1;
    } else {
        echo "<h2>" . _("Completed Projects") . "</h2>\n";
        echo "<p class='center-align'>";
        echo sprintf(
            _('%s titles preserved for the world!'),
            number_format(total_completed_projects())
        );
        echo "</p>";
        echo "<table>\n";
        $num_months = 12;
    }
    $thismonth = idate("n");
    $thisyear = idate("Y");
    for ($months_ago = 0; $months_ago <= $num_months; $months_ago++) {
        // midnight that begins the 1st day of this month and the next:
        $begindate = mktime(0, 0, 0, $thismonth - $months_ago, 1, $thisyear);
        $enddate = mktime(0, 0, 0, $thismonth - $months_ago + 1, 1, $thisyear);

        $displaydate = icu_date("MMM y", $begindate);

        $result = DPDatabase::query("
            SELECT COUNT(*) as totalprojects
            FROM projects
            WHERE modifieddate >= $begindate
                and modifieddate <= $enddate
                and state = '".PROJ_SUBMIT_PG_POSTED."'
        ");
        $row = mysqli_fetch_assoc($result);
        $totalprojects = $row["totalprojects"];

        if ($terse) {
            // TRANSLATORS: string is in the format: $totalprojects in $date
            // where $date is a localized string with the month and year
            echo sprintf(_('%1$d in %2$s'), $totalprojects, $displaydate) . "&nbsp;&mdash;&nbsp;";
        } else {
            echo "<tr>";
            echo   "<td class='month'>";
            echo     "$displaydate&nbsp;&mdash;";
            echo   "</td>";
            echo   "<td class='count'>";
            echo     "&nbsp;$totalprojects";
            echo   "</td>";
            echo "</tr>";
            echo "\n";
        }
    }
    if ($terse) {
        echo "<a href='$code_url/list_etexts.php?x=g&amp;sort=5'>" . _("More...") . "</a>\n";
    } else {
        echo "</table>\n";
    }
}

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

function show_key_help_links(): void
{
    $faq_central_url = get_faq_url("faq_central.php");
    $p_guide_url = get_faq_url("proofreading_guidelines.php");
    $f_guide_url = get_faq_url("formatting_guidelines.php");
    $p_summary = get_faq_url("proofing_summary.pdf");
    $f_summary = get_faq_url("formatting_summary.pdf");

    $items = [
        "<a href='$faq_central_url'>"._("Frequently Asked Questions")."</a>",

        "<a href='$p_guide_url'>"._("Proofreading Guidelines")."</a>".
        " <span class='nowrap'>(<a href='$p_summary'>"._("PDF Summary")."</a></span>)",

        "<a href='$f_guide_url'>"._("Formatting Guidelines")."</a>".
        " <span class='nowrap'>(<a href='$f_summary'>"._("PDF Summary")."</a></span>)",
    ];

    $url = get_faq_url("official-docs");
    if ($url) {
        $items[] = "<a href='$url'>"._("Other Official Documentation")."</a>";
    }

    $url = get_faq_url("request-support");
    if ($url) {
        $items[] = "<a href='$url'>"._("Request Support")."</a>";
    }

    echo "<div id='key-help-documents'>";
    echo "<h2>"._("Key Help Documents")."</h2>";
    echo "<ul>\n";

    foreach ($items as $item) {
        echo "<li>$item</li>\n";
    }
    echo "</ul>\n";
    echo "</div>\n";
}

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

function show_donation_stuff(): void
{
    $pgdp_wiki_url = "https://www.pgdp.net/wiki";
    $DPF_home_url = "$pgdp_wiki_url/Distributed_Proofreaders_Foundation";
    $DPF_donor_url = "$pgdp_wiki_url/DPFoundation:Information_for_Donors";

    echo "<div>";
    echo "<p class='small sans-serif no-margin'>";
    echo sprintf(
        _("Thank you for supporting <b>DP</b>! You can also support the site by making a donation to the non-profit <a href='%s'>Distributed Proofreaders Foundation</a>."),
        $DPF_home_url
    );
    echo "</p>\n";

    echo "<div class='center-align' style='padding-top: 3px;'>";
    echo "<button type='button' onclick='window.open(\"$DPF_donor_url\");' class='button bold' style='font-size: 1em; box-shadow: 2px 2px;'>";
    echo _("Donate");
    echo "</button>";
    echo "</div>";

    echo "</div>\n";
    echo "<hr class='divider'>\n";
}

function show_social_media_links(): void
{
    // insert social media links
    $social_links = [
        "WordPress" => [
            "class" => "fab fa-wordpress fa-2x",
            "url" => "https://blog.pgdp.net",
        ],
        "Mastodon" => [
            "class" => "fab fa-mastodon fa-2x",
            "url" => "https://universeodon.com/@DProofreaders",
            "rel" => "me",
        ],
        "Facebook" => [
            "class" => "fab fa-facebook-f fa-2x",
            "url" => "https://www.facebook.com/distributed.proofreaders/",
        ],
        "GitHub" => [
            "class" => "fab fa-github fa-2x",
            "url" => "https://github.com/DistributedProofreaders/dproofreaders/blob/master/README.md",
        ],
    ];
    echo "<div class='center-align'>";

    $links = [];
    foreach ($social_links as $name => $data) {
        $class = $data["class"];
        $url = $data["url"];
        $rel = $data["rel"] ?? "";
        $links[] = "<a style='text-decoration: none;' href='$url' rel='$rel' aria-label='$name'>" .
            "<i aria-hidden='true' class='$class' title='$name'></i>" .
            "</a>";
    }

    echo join(" &nbsp; ", $links);

    echo "</div>";
    echo "<hr class='divider'>\n";
}

// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

/**
 * Calculate progress bar size and color properties
 *
 * A simple progress bar can be created by using the following HTML:
 * ```
 * <div class='progressbar $progress_bar_class' style='width: $width%;'>&nbsp;</div>
 * ```
 *
 * The <div> can be placed inside another container used to control
 * the total width. This function assists in calculating the $color and $width
 * values used above in addition to returning the actual percentage of the
 * goal achieved. In order for the progress bars to be themable, a class name
 * is returned, instead of an actual color.
 *
 * Returns three values via a non-associative array():
 * - progress_bar_width - percentage width of the progress bar in range [0-100]
 * - progress_bar_class - class for color of progress bar using step-wise colors.
 *   The classes will need to be defined in layout.less
 *   for them to be applied to the progress bar.
 * - percent_complete   - actual percentage complete in whole numbers
 *
 * @param int $actual
 *   Actual value obtained
 * @param int $goal
 *   Goal for the day
 * @param bool|'bar'|'month' $prorate_goal_for_color
 *   - If true or 'bar', the returned color will be calculated based
 *   on how much of the current day has passed.
 *   - If 'month'  the color will be based on how much of the month has passed.
 *   This is useful so that at the beginning of a new timeframe the
 *   bar isn't at the low color.
 * @param ?array<int, string> $color_thresholds
 *   Associative array containing the class names to use for
 *   each percentage completed range, eg:
 *   `[100 => "goal-on-target", 75 => "goal-maybe", 0 => "goal-unlikely"]
 * @return list{int, string, float}
 */
function calculate_progress_bar_properties(int $actual, int $goal, bool|string $prorate_goal_for_color = true, ?array $color_thresholds = null): array
{
    // Define the color classes used for the status bar graph
    if (!is_array($color_thresholds)) {
        // Thresholds defined here are assumed to be highest to
        // lowest. Thresholds passed into this function are sorted.
        $color_thresholds = [100 => "goal-on-target", 75 => "goal-maybe", 0 => "goal-unlikely"];
    } else {
        krsort($color_thresholds);
    }

    // calculate the width and percentage complete
    if ($goal > 0) {
        $percent_complete = ceil(($actual / $goal) * 100);
        if ($percent_complete < 0) {
            $percent_complete = 0;
        }
        $progress_bar_width = min($percent_complete, 100);
    } else {
        $percent_complete = 100;
        $progress_bar_width = 100;
    }

    // Calculate the progress bar color scaling based on the time of day.
    if ($prorate_goal_for_color === 'bar' || $prorate_goal_for_color === true) {
        $t_start_of_today = mktime(0, 0, 0, idate('m'), idate('d'), idate('y'));
        $fraction_of_time_passed = (time() - $t_start_of_today) / (60 * 60 * 24);
        // Note: Calculation assumes a 24-hour day which is true except
        // possibly for the first and last days of daylight saving time
        // depending on how PHP calculates DST in the mktime() call.
    } elseif ($prorate_goal_for_color == 'month') {
        $t_start_of_month = mktime(0, 0, 0, idate('m'), 1, idate('y'));
        $fraction_of_time_passed = (time() - $t_start_of_month) / (60 * 60 * 24 * idate("t"));
    } else {
        $fraction_of_time_passed = 1;
    }

    foreach ($color_thresholds as $threshold => $class) {
        if ($percent_complete >= ($threshold * $fraction_of_time_passed)) {
            $progress_bar_class = $class;
            break;
        }
    }

    return [$progress_bar_width, $progress_bar_class, $percent_complete];
}

// -----------------------------------------------------------------------------

/**
 * Given file name relative to $dyn_dir, find a matching image by testing
 * for all web image extensions and return the full URL in $dyn_url.
 *
 * If no image is found for the file name, the function returns NULL.
 */
function get_dyn_image_url_for_file(string $filename): ?string
{
    $image_extensions = ["", ".png", ".jpg", ".gif"];

    foreach ($image_extensions as $extension) {
        $test_path = SiteConfig::get()->dyn_dir . "/code_images/$filename$extension";
        $test_url = SiteConfig::get()->dyn_url . "/code_images/$filename$extension";
        if (file_exists($test_path)) {
            return $test_url;
        }
    }

    return null;
}

/**
 * Given a page basename return an <img> element for it
 */
function get_page_header_image(string $image): string
{
    // Try a locale-less image first
    $dyn_url = get_dyn_image_url_for_file("page_header/$image");
    if ($dyn_url) {
        return "<img style='max-width: 100%;' src='$dyn_url'>";
    }

    // Now try a locale-based one
    $locale = get_desired_language();
    $dyn_url = get_dyn_image_url_for_file("page_header/$locale/$image");
    if ($dyn_url) {
        return "<img style='max-width: 100%;' src='$dyn_url'>";
    }

    // Fall back to nothing
    return "";
}

/**
 * Output a tab bar of various view modes and a selected mode
 * @template Mode of string|int
 * @param array<Mode, array{label: string, url?: string, postscript?: string, ...}> $view_modes
 *   A complex associative array, eg:
 *   ```
 *   [
 *       "mode1" => [
 *           "label" => "Tab label",
 *           "url" => "",         # optional URL
 *           "postscript" => "",  # optional postscript for after tab bar
 *       ],
 *       "mode2" => [
 *       ], ...
 *   ]
 *   ```
 * @param Mode $selected_mode
 *   Which view mode (a key in $view_modes) is currently selected
 * @param string $view_variable
 *   The URL parameter to use when selecting a new mode,
 *   most commonly "show" but it can be anything
 * @param string $url_addition
 *   An optional string that will be appended to the URL. This can
 *   be other page parameters and/or a page anchor
 * @param 'full'|'auto' $display_mode
 *   - full will cause the bar to span the entire page
 *   - auto will only use as much horizontal space as needed.
 */
function output_tab_bar(
    array $view_modes,
    string|int $selected_mode,
    string $view_variable,
    string $url_addition = "",
    string $display_mode = "full"
): void {
    $div_style = $display_mode == "auto" ? "style='width: auto;'" : "";
    $clear_style = $display_mode == "auto" ? "style='clear: left;'" : "style='clear: both;'";

    echo "<div class='tabs' $div_style>";
    echo "<ul>";

    foreach ($view_modes as $setting => $setting_values) {
        $label = $setting_values["label"];
        if ($selected_mode == $setting) {
            echo "<li class='current-tab'><a>" . html_safe($label) . "</a></li>";
        } else {
            if (@$setting_values["url"]) {
                $url = $setting_values["url"];
            } else {
                $url = "?{$view_variable}=$setting";
                if (!str_starts_with($url_addition, "#")) {
                    $url .= "&amp;";
                }
                $url .= $url_addition;
            }
            echo "<li><a href='" . attr_safe($url) . "'>" . html_safe($label) . "</a></li>";
        }
    }

    echo "</ul>";
    echo "</div>";
    echo "<div $clear_style></div>";

    if (isset($view_modes[$selected_mode]["postscript"])) {
        echo "<p>" . $view_modes[$selected_mode]["postscript"] . "</p>";
    }
}
