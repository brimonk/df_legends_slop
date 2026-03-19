// Brian Chrzanowski
// DF Slop Tube Project
//
// 1. Parse Legends Mode XML for Historical Figures

#define COMMON_IMPLEMENTATION
#include "common.h"

#include <libxml/parser.h>
#include <libxml/tree.h>

char *REGION_TYPES[] = {
    "Desert",
    "Forest",
    "Glacier",
    "Grassland",
    "Hills",
    "Lake",
    "Mountains",
    "Ocean",
    "Tundra",
    "Wetland",
};

char *UNDERGROUND_TYPES[] = {
    "cavern",
    "magma",
    "underworld",
};

char *SITE_TYPES[] = {
    "camp",
    "castle",
    "cave",
    "dark fortress",
    "dark pits",
    "forest retreat",
    "fort",
    "fortress",
    "fortress",
    "hamlet",
    "hillocks",
    "labyrinth",
    "lair",
    "monastery",
    "mountain hall",
    "mountain halls",
    "mysterious dungeon",
    "mysterious lair",
    "mysterious palace",
    "shrine",
    "tomb",
    "tower",
    "town",
    "vault",
};

typedef struct LegendsRegion {
    i32 id;   // 'id' from the XML (mostly for padding)
    i32 type; // index into the REGION_TYPES table
    char *name;
} LegendsRegion;

typedef struct LegendsUndergroundRegion {
    i32 id;
    i32 type;
    i32 depth;
} LegendsUndergroundRegion;

typedef struct LegendsSite {
    i32 id;
    i32 type;
    i32 coord_x;
    i32 coord_y;
    i32 rect_x0;
    i32 rect_y0;
    i32 rect_x1;
    i32 rect_y1;
    char *name;
} LegendsSite;

typedef struct LegendsArtifact {
    i32 id;
    i32 holder_id;
    i32 site_id;
    char *name;        // this is the nicely printed name
    char *name_string; // this is like the funny dwarf name
    i32 page_number;
    i32 page_written_content_id;
    i32 writing_written_content_id;
    i32 structure_local_id;
    i32 subregion_id;
    i32 abs_tile_x;
    i32 abs_tile_y;
    i32 abs_tile_z;
} LegendsArtifact;

typedef struct LegendsHistoricalEra {
    i64 start_year;
    char *name;
} LegendsHistoricalEra;

typedef struct LegendsEventCollection {
    i32 id;
    i32 start_year;
    i64 start_seconds72;
    i32 end_year;
    i64 end_seconds72;
    i32 *event;
    i32 type;
    i32 civ_id;
    i32 occasion_id;
    i32 ordinal;
} LegendsEventCollection;

typedef struct LegendsParse {
    LegendsRegion *regions;
    LegendsUndergroundRegion *underground_regions;
    LegendsSite *sites;
    LegendsHistoricalEra *historical_eras;
} LegendsParse;

i32 find_enum_string(char **arr, size_t size, char *region_type)
{
    for (i32 i = 0; i < size; i++)
        if (streq(arr[i], region_type))
            return i;
    return -1;
}

xmlNode *find_by_tag(xmlNode *parent, const char *name)
{
    for (xmlNode *curr = parent->children; curr; curr = curr->next) {
        if (curr->type == XML_ELEMENT_NODE && xmlStrcmp(curr->name, (const xmlChar *)name) == 0) {
            return curr;
        }
    }
    return NULL;
}

// parse_regions:
i32 parse_regions(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("regions", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        if (!streq("region", (char *)curr->name)) {
            printf("found %s instead of 'region'\n", curr->name);
            assert(streq("region", (char *)curr->name));
        }

        xmlNode *id   = find_by_tag(curr, "id");
        xmlNode *name = find_by_tag(curr, "name");
        xmlNode *type = find_by_tag(curr, "type");

        assert(id);
        assert(name);
        assert(type);

        i32 region_idx = find_enum_string(REGION_TYPES, ARRSIZE(REGION_TYPES), (char *)type->children->content);
        if (region_idx < 0) {
            printf("could not find %s in region lookup\n", type->children->content);
            assert(region_idx < 0);
        }

        LegendsRegion region = {
            .id = atoi((char *)id->children->content),
            .name = strdup((char *)name->children->content),
            .type = region_idx
        };

        arrput(state->regions, region);
    }

    return count;
}

i32 parse_underground_regions(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("underground_regions", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("underground_region", (char *)curr->name));

        xmlNode *id    = find_by_tag(curr, "id");
        xmlNode *depth = find_by_tag(curr, "depth");
        xmlNode *type  = find_by_tag(curr, "type");

        assert(id);
        assert(depth);
        assert(type);

        i32 type_idx = find_enum_string(UNDERGROUND_TYPES, ARRSIZE(UNDERGROUND_TYPES), (char *)type->children->content);
        if (type_idx < 0) {
            printf("could not find '%s' in type lookup\n", type->children->content);
            assert(type_idx < 0);
        }

        LegendsUndergroundRegion underground_region = {
            .id = atoi((char *)id->children->content),
            .depth = atoi((char *)depth->children->content),
            .type = type_idx
        };

        arrput(state->underground_regions, underground_region);
    }

    return count;
}

i32 parse_site_coord(char *s, i32 coord)
{
    if (coord == 0) {
        return atoi(s);
    } else if (coord == 1) {
        return atoi(strchr(s, ',') + 1);
    } else {
        return -1;
    }
}

void parse_site_rectangle(char *s, i32 *x0, i32 *y0, i32 *x1, i32 *y1)
{
    char copy[128];

    assert(strlen(s) < sizeof copy);
    strncpy(copy, s, sizeof copy);

    i32 i = 0;

    for (char *t = strtok(copy, ",;"); t; t = strtok(NULL, ",;")) {
        switch (i) {
            case 0:
                *x0 = atoi(t);
                break;

            case 1:
                *y0 = atoi(t);
                break;

            case 2:
                *x1 = atoi(t);
                break;

            case 3:
                *y1 = atoi(t);
                break;
        }

        i++;
    }
}

i32 parse_sites(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("sites", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("site", (char *)curr->name));

        xmlNode *id     = find_by_tag(curr, "id");
        xmlNode *type   = find_by_tag(curr, "type");
        xmlNode *name   = find_by_tag(curr, "name");
        xmlNode *coords = find_by_tag(curr, "coords");
        xmlNode *rectangle = find_by_tag(curr, "rectangle");

        assert(id);
        assert(type);

        i32 type_idx = find_enum_string(SITE_TYPES, ARRSIZE(SITE_TYPES), (char *)type->children->content);
        if (type_idx < 0) {
            printf("could not find '%s' in type lookup\n", type->children->content);
            assert(type_idx < 0);
        }

        i32 x0 = 0, y0 = 0, x1 = 0, y1 = 0;

        parse_site_rectangle((char *)rectangle->children->content, &x0, &y0, &x1, &y1);

        LegendsSite site = {
            .id = atoi((char *)id->children->content),
            .type = type_idx,
            .coord_x = parse_site_coord((char *)coords->children->content, 0),
            .coord_y = parse_site_coord((char *)coords->children->content, 1),
            .rect_x0 = x0,
            .rect_y0 = y0,
            .rect_x1 = x1,
            .rect_y1 = y1,
            .name = strdup((char *)name->children->content),
        };

        arrput(state->sites, site);
    }

    return count;
}

i32 parse_world_constructions(LegendsParse *state, xmlNode *node)
{
    // TODO I don't even know what's in here.
    i32 count = 0;
    return count;
}

i32 parse_artifacts(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("artifacts", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("artifact", (char *)curr->name));
    }

    return count;
}

i32 parse_historical_figures(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("historical_figures", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("historical_figure", (char *)curr->name));
    }

    return count;
}

i32 parse_entity_populations(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("entity_populations", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("entity_population", (char *)curr->name));
    }

    return count;
}

i32 parse_entities(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("entities", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("entity", (char *)curr->name));
    }

    return count;
}

i32 parse_historical_events(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("historical_events", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("historical_event", (char *)curr->name));
    }

    return count;
}

i32 parse_historical_event_collections(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("historical_event_collections", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("historical_event_collection", (char *)curr->name));
    }

    return count;
}

i32 parse_historical_eras(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("historical_eras", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("historical_era", (char *)curr->name));

        xmlNode *name       = find_by_tag(curr, "name");
        xmlNode *start_year = find_by_tag(curr, "start_year");

        assert(name);
        assert(start_year);

        LegendsHistoricalEra era = {
            .name = strdup((char *)name->children->content),
            .start_year = atol((char *)start_year->children->content),
        };

        arrput(state->historical_eras, era);
    }

    return count;
}

i32 parse_written_contents(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("written_contents", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("written_content", (char *)curr->name));
    }

    return count;
}

i32 parse_poetic_forms(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("poetic_forms", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("poetic_form", (char *)curr->name));
    }

    return count;
}

i32 parse_musical_forms(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("musical_forms", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("musical_form", (char *)curr->name));
    }

    return count;
}

i32 parse_dance_forms(LegendsParse *state, xmlNode *node)
{
    i32 count = 0;

    assert(streq("dance_forms", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type != XML_ELEMENT_NODE)
            continue;

        assert(streq("dance_form", (char *)curr->name));
    }

    return count;
}

// parse_df_world: parses the "df_world" nodes
LegendsParse *parse_df_world(xmlNode *node)
{
    LegendsParse *state = calloc(1, sizeof(*state));

    assert(streq("df_world", (char *)node->name));

    for (xmlNode *curr = node->children; curr; curr = curr->next) {
        if (curr->type == XML_ELEMENT_NODE) {
            const char *name = (const char *)curr->name;

            if (streq(name, "regions")) {
                parse_regions(state, curr);
            } else if (streq(name, "underground_regions")) {
                parse_underground_regions(state, curr);
            } else if (streq(name, "sites")) {
                parse_sites(state, curr);
            } else if (streq(name, "world_constructions")) {
                parse_world_constructions(state, curr);
            } else if (streq(name, "artifacts")) {
                parse_artifacts(state, curr);
            } else if (streq(name, "historical_figures")) {
                parse_historical_figures(state, curr);
            } else if (streq(name, "entity_populations")) {
                parse_entity_populations(state, curr);
            } else if (streq(name, "entities")) {
                parse_entities(state, curr);
            } else if (streq(name, "historical_events")) {
                parse_historical_events(state, curr);
            } else if (streq(name, "historical_event_collections")) {
                parse_historical_event_collections(state, curr);
            } else if (streq(name, "historical_eras")) {
                parse_historical_eras(state, curr);
            } else if (streq(name, "written_contents")) {
                parse_written_contents(state, curr);
            } else if (streq(name, "poetic_forms")) {
                parse_poetic_forms(state, curr);
            } else if (streq(name, "musical_forms")) {
                parse_musical_forms(state, curr);
            } else if (streq(name, "dance_forms")) {
                parse_dance_forms(state, curr);
            } else {
                printf("Unknown Element: %s\n", curr->name);
            }
        }
    }

    return state;
}

void print_node(xmlNode *node)
{
    for (xmlNode *curr = node; curr; curr = curr->next) {
        if (curr->type == XML_ELEMENT_NODE) {
            printf("Element: %s\n", curr->name);

            for (xmlAttr *attr = curr->properties; attr; attr = attr->next) {
                xmlChar *value = xmlNodeListGetString(curr->doc, attr->children, 1);
                printf("  Attribute: %s = %s\n", attr->name, value);
                xmlFree(value);
            }
        } else if (curr->type == XML_TEXT_NODE && curr->content) {
            if (xmlStrlen(curr->content) > 1) {
                printf("  Text: %s\n", curr->content);
            }
        }

        print_node(curr->children);
    }
}

int main(int argc, char **argv)
{
    const char *filename = argv[1];

    xmlInitParser();

    xmlDoc *doc = xmlReadFile(filename, NULL, 0);
    if (doc == NULL) {
        fprintf(stderr, "Couldn't parse '%s'\n", filename);
        exit(1);
    }

    xmlNode *root = xmlDocGetRootElement(doc);
    if (root == NULL) {
        fprintf(stderr, "Empty document\n");
        xmlFreeDoc(doc);
        exit(1);
    }

    LegendsParse *state = parse_df_world(root);

    printf("regions            : %ld\n", arrlen(state->regions));
    printf("underground_regions: %ld\n", arrlen(state->underground_regions));
    printf("sites              : %ld\n", arrlen(state->sites));
    printf("historical_eras    : %ld\n", arrlen(state->historical_eras));

    xmlFreeDoc(doc);

    xmlCleanupParser();
}
