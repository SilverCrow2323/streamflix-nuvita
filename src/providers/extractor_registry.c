#include <string.h>

#include "streamflix/extractor_registry.h"

static const SfExtractorDescriptor g_extractors[] = {
    { "firestream", "Firestream", "FirestreamExtractor()", SF_EXTRACTOR_RESEARCH },
    { "jk-player", "JK Player", "JKPlayerExtractor()", SF_EXTRACTOR_RESEARCH },
    { "rabbitstream", "Rabbitstream", "RabbitstreamExtractor()", SF_EXTRACTOR_RESEARCH },
    { "rabbitstream-extractor-megacloud", "Rabbitstream Extractor / Megacloud", "RabbitstreamExtractor.MegacloudExtractor()", SF_EXTRACTOR_RESEARCH },
    { "rabbitstream-extractor-dokicloud", "Rabbitstream Extractor / Dokicloud", "RabbitstreamExtractor.DokicloudExtractor()", SF_EXTRACTOR_RESEARCH },
    { "rabbitstream-extractor-premium-embeding", "Rabbitstream Extractor / Premium Embeding", "RabbitstreamExtractor.PremiumEmbedingExtractor()", SF_EXTRACTOR_RESEARCH },
    { "upzone", "Upzone", "UpzoneExtractor()", SF_EXTRACTOR_RESEARCH },
    { "streamhub", "Streamhub", "StreamhubExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vtube", "Vtube", "VtubeExtractor()", SF_EXTRACTOR_RESEARCH },
    { "nuupload", "Nuupload", "NuuploadExtractor()", SF_EXTRACTOR_RESEARCH },
    { "voe", "Voe", "VoeExtractor()", SF_EXTRACTOR_RESEARCH },
    { "streamtape", "Streamtape", "StreamtapeExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidoza", "Vidoza", "VidozaExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidsrc-to", "Vidsrc To", "VidsrcToExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidplay", "Vidplay", "VidplayExtractor()", SF_EXTRACTOR_RESEARCH },
    { "nekostream", "Nekostream", "NekostreamExtractor()", SF_EXTRACTOR_RESEARCH },
    { "filemoon", "Filemoon", "FilemoonExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidplay-extractor-my-cloud", "Vidplay Extractor / My Cloud", "VidplayExtractor.MyCloud()", SF_EXTRACTOR_RESEARCH },
    { "vidplay-extractor-vidplay-online", "Vidplay Extractor / Vidplay Online", "VidplayExtractor.VidplayOnline()", SF_EXTRACTOR_RESEARCH },
    { "my-file-storage", "My File Storage", "MyFileStorageExtractor()", SF_EXTRACTOR_RESEARCH },
    { "moflix", "Moflix", "MoflixExtractor()", SF_EXTRACTOR_RESEARCH },
    { "m-stream-day", "M Stream Day", "MStreamDayExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidsrc-net", "Vidsrc Net", "VidsrcNetExtractor()", SF_EXTRACTOR_RESEARCH },
    { "stream-wish", "Stream Wish", "StreamWishExtractor()", SF_EXTRACTOR_RESEARCH },
    { "stream-wish-extractor-uqloads-xyz", "Stream Wish Extractor / Uqloads Xyz", "StreamWishExtractor.UqloadsXyz()", SF_EXTRACTOR_RESEARCH },
    { "stream-wish-extractor-swish", "Stream Wish Extractor / Swish", "StreamWishExtractor.SwishExtractor()", SF_EXTRACTOR_RESEARCH },
    { "stream-wish-extractor-hlswish", "Stream Wish Extractor / Hlswish", "StreamWishExtractor.HlswishExtractor()", SF_EXTRACTOR_RESEARCH },
    { "stream-wish-extractor-playerwish", "Stream Wish Extractor / Playerwish", "StreamWishExtractor.PlayerwishExtractor()", SF_EXTRACTOR_RESEARCH },
    { "stream-wish-extractor-swift-players", "Stream Wish Extractor / Swift Players", "StreamWishExtractor.SwiftPlayersExtractor()", SF_EXTRACTOR_RESEARCH },
    { "two-embed", "Two Embed", "TwoEmbedExtractor()", SF_EXTRACTOR_RESEARCH },
    { "chillx", "Chillx", "ChillxExtractor()", SF_EXTRACTOR_RESEARCH },
    { "chillx-extractor-jean", "Chillx Extractor / Jean", "ChillxExtractor.JeanExtractor()", SF_EXTRACTOR_RESEARCH },
    { "moviesapi", "Moviesapi", "MoviesapiExtractor()", SF_EXTRACTOR_RESEARCH },
    { "closeload", "Closeload", "CloseloadExtractor()", SF_EXTRACTOR_RESEARCH },
    { "lulu-vdo", "Lulu Vdo", "LuluVdoExtractor()", SF_EXTRACTOR_RESEARCH },
    { "fastream", "Fastream", "FastreamExtractor()", SF_EXTRACTOR_RESEARCH },
    { "dood-la", "Dood La", "DoodLaExtractor()", SF_EXTRACTOR_RESEARCH },
    { "dood-la-extractor-dood-li", "Dood La Extractor / Dood Li", "DoodLaExtractor.DoodLiExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vid-ply", "Vid Ply", "VidPlyExtractor()", SF_EXTRACTOR_RESEARCH },
    { "maga-savor", "Maga Savor", "MagaSavorExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vid-mo-ly", "Vid Mo Ly", "VidMoLyExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vid-mo-ly-extractor-to-domain", "Vid Mo Ly Extractor / To Domain", "VidMoLyExtractor.ToDomain()", SF_EXTRACTOR_RESEARCH },
    { "video-sib-net", "Video Sib Net", "VideoSibNetExtractor()", SF_EXTRACTOR_RESEARCH },
    { "save-files", "Save Files", "SaveFilesExtractor()", SF_EXTRACTOR_RESEARCH },
    { "big-warp", "Big Warp", "BigWarpExtractor()", SF_EXTRACTOR_RESEARCH },
    { "dood-la-extractor-dood", "Dood La Extractor / Dood", "DoodLaExtractor.DoodExtractor()", SF_EXTRACTOR_RESEARCH },
    { "load-x", "Load X", "LoadXExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vid-hide", "Vid Hide", "VidHideExtractor()", SF_EXTRACTOR_RESEARCH },
    { "veev", "Veev", "VeevExtractor()", SF_EXTRACTOR_RESEARCH },
    { "ridoo", "Ridoo", "RidooExtractor()", SF_EXTRACTOR_RESEARCH },
    { "ustr", "USTR", "USTRExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vid-guard", "Vid Guard", "VidGuardExtractor()", SF_EXTRACTOR_RESEARCH },
    { "okru", "Okru", "OkruExtractor()", SF_EXTRACTOR_RESEARCH },
    { "stream-sb", "Stream SB", "StreamSBExtractor()", SF_EXTRACTOR_RESEARCH },
    { "mp4-upload", "Mp4 Upload", "Mp4UploadExtractor()", SF_EXTRACTOR_RESEARCH },
    { "streamlare", "Streamlare", "StreamlareExtractor()", SF_EXTRACTOR_RESEARCH },
    { "ninja-stream", "Ninja Stream", "NinjaStreamExtractor()", SF_EXTRACTOR_RESEARCH },
    { "uch", "Uch", "UchExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vix-src", "Vix Src", "VixSrcExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vixcloud", "Vixcloud", "VixcloudExtractor()", SF_EXTRACTOR_PORTABLE },
    { "goodstream", "Goodstream", "GoodstreamExtractor()", SF_EXTRACTOR_RESEARCH },
    { "lamovie", "Lamovie", "LamovieExtractor()", SF_EXTRACTOR_RESEARCH },
    { "uqload", "Uqload", "UqloadExtractor()", SF_EXTRACTOR_RESEARCH },
    { "mail-ru", "Mail Ru", "MailRuExtractor()", SF_EXTRACTOR_RESEARCH },
    { "mix-drop", "Mix Drop", "MixDropExtractor()", SF_EXTRACTOR_RESEARCH },
    { "supervideo", "Supervideo", "SupervideoExtractor()", SF_EXTRACTOR_RESEARCH },
    { "dropload", "Dropload", "DroploadExtractor()", SF_EXTRACTOR_RESEARCH },
    { "rpmvid", "Rpmvid", "RpmvidExtractor()", SF_EXTRACTOR_RESEARCH },
    { "your-upload", "Your Upload", "YourUploadExtractor()", SF_EXTRACTOR_RESEARCH },
    { "plus-pomla", "Plus Pomla", "PlusPomlaExtractor()", SF_EXTRACTOR_RESEARCH },
    { "oneupload", "Oneupload", "OneuploadExtractor()", SF_EXTRACTOR_RESEARCH },
    { "fsvid", "Fsvid", "FsvidExtractor()", SF_EXTRACTOR_RESEARCH },
    { "google-drive", "Google Drive", "GoogleDriveExtractor()", SF_EXTRACTOR_RESEARCH },
    { "pcloud", "Pcloud", "PcloudExtractor()", SF_EXTRACTOR_RESEARCH },
    { "amazon-drive", "Amazon Drive", "AmazonDriveExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidzy", "Vidzy", "VidzyExtractor()", SF_EXTRACTOR_RESEARCH },
    { "gupload", "Gupload", "GuploadExtractor()", SF_EXTRACTOR_RESEARCH },
    { "stream-up", "Stream Up", "StreamUpExtractor()", SF_EXTRACTOR_RESEARCH },
    { "einschalten", "Einschalten", "EinschaltenExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vid-link", "Vid Link", "VidLinkExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidsrc-ru", "Vidsrc Ru", "VidsrcRuExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidflix", "Vidflix", "VidflixExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidrock", "Vidrock", "VidrockExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidzee", "Vidzee", "VidzeeExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidnest", "Vidnest", "VidnestExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidnest-tmdb-resolver", "Vidnest Tmdb Resolver", "VidnestTmdbResolver()", SF_EXTRACTOR_RESEARCH },
    { "prime-src", "Prime Src", "PrimeSrcExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidora", "Vidora", "VidoraExtractor()", SF_EXTRACTOR_RESEARCH },
    { "gx-player", "Gx Player", "GxPlayerExtractor()", SF_EXTRACTOR_RESEARCH },
    { "up-zur", "Up Zur", "UpZurExtractor()", SF_EXTRACTOR_RESEARCH },
    { "dailymotion", "Dailymotion", "DailymotionExtractor()", SF_EXTRACTOR_PORTABLE },
    { "api-voir-film", "Api Voir Film", "ApiVoirFilmExtractor()", SF_EXTRACTOR_RESEARCH },
    { "streamix", "Streamix", "StreamixExtractor()", SF_EXTRACTOR_RESEARCH },
    { "share-cloudy", "Share Cloudy", "ShareCloudyExtractor()", SF_EXTRACTOR_RESEARCH },
    { "streamruby", "Streamruby", "StreamrubyExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidara", "Vidara", "VidaraExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidsonic", "Vidsonic", "VidsonicExtractor()", SF_EXTRACTOR_RESEARCH },
    { "hxfile", "Hxfile", "HxfileExtractor()", SF_EXTRACTOR_RESEARCH },
    { "zilla", "Zilla", "ZillaExtractor()", SF_EXTRACTOR_RESEARCH },
    { "p-drain", "P Drain", "PDrainExtractor()", SF_EXTRACTOR_RESEARCH },
    { "maxstream", "Maxstream", "MaxstreamExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidx-go", "Vidx Go", "VidxGoExtractor()", SF_EXTRACTOR_RESEARCH },
    { "vidlove", "Vidlove", "VidloveExtractor()", SF_EXTRACTOR_RESEARCH },
    { "videm", "Videm", "VidemExtractor()", SF_EXTRACTOR_RESEARCH },
    { "hexload", "Hexload", "HexloadExtractor()", SF_EXTRACTOR_RESEARCH },
    { "movie-master", "Movie Master", "MovieMasterExtractor()", SF_EXTRACTOR_RESEARCH },
    { "delta-bit", "Delta Bit", "DeltaBitExtractor()", SF_EXTRACTOR_RESEARCH },
    { "turbovid", "Turbovid", "TurbovidExtractor()", SF_EXTRACTOR_RESEARCH },
    { "videoapp", "Videoapp", "VideoappExtractor()", SF_EXTRACTOR_RESEARCH },
    { "turbovio", "Turbovio", "TurbovioExtractor()", SF_EXTRACTOR_RESEARCH },
    { "abyss", "Abyss", "AbyssExtractor()", SF_EXTRACTOR_RESEARCH },
    { "embedbandit", "Embedbandit", "EmbedbanditExtractor()", SF_EXTRACTOR_RESEARCH },
    { "direct-hls", "Direct HTTPS HLS", "NativeDirectHlsExtractor", SF_EXTRACTOR_AVAILABLE }
};

size_t sf_extractor_registry_count(void)
{
    return sizeof(g_extractors) / sizeof(g_extractors[0]);
}

const SfExtractorDescriptor *sf_extractor_registry_get(size_t index)
{
    if (index >= sf_extractor_registry_count()) {
        return NULL;
    }
    return &g_extractors[index];
}

const SfExtractorDescriptor *sf_extractor_registry_find(const char *id)
{
    size_t i;
    if (id == NULL || id[0] == '\0') {
        return NULL;
    }
    for (i = 0; i < sf_extractor_registry_count(); ++i) {
        if (strcmp(g_extractors[i].id, id) == 0) {
            return &g_extractors[i];
        }
    }
    return NULL;
}
